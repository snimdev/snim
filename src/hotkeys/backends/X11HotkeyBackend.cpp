#include "hotkeys/backends/X11HotkeyBackend.h"

#include "hotkeys/HotkeyBindings.h"
#include "hotkeys/X11KeyMapping.h"

#include <QCoreApplication>
#include <QGuiApplication>
#include <QMetaObject>

#include <xcb/xcb.h>

#include <cstdlib>

namespace Hotkeys {

namespace {

xcb_connection_t *x11Connection()
{
    auto *x11 = qGuiApp ? qGuiApp->nativeInterface<QNativeInterface::QX11Application>() : nullptr;
    return x11 ? x11->connection() : nullptr;
}

std::optional<X11KeyboardMap> readKeyboardMap(xcb_connection_t *conn)
{
    const xcb_setup_t *setup = xcb_get_setup(conn);
    const int first = setup->min_keycode;
    const int count = setup->max_keycode - setup->min_keycode + 1;
    xcb_generic_error_t *error = nullptr;
    xcb_get_keyboard_mapping_reply_t *reply = xcb_get_keyboard_mapping_reply(
        conn, xcb_get_keyboard_mapping(conn, quint8(first), quint8(count)), &error);
    if (!reply) {
        std::free(error);
        return std::nullopt;
    }
    X11KeyboardMap map;
    map.firstKeycode = first;
    map.keysymsPerKeycode = reply->keysyms_per_keycode;
    const xcb_keysym_t *syms = xcb_get_keyboard_mapping_keysyms(reply);
    const int length = xcb_get_keyboard_mapping_keysyms_length(reply);
    for (int i = 0; i < length; ++i)
        map.keysyms.append(syms[i]);
    std::free(reply);
    return map;
}

} // namespace

bool X11HotkeyBackend::isX11Session()
{
    return x11Connection() != nullptr;
}

X11HotkeyBackend::X11HotkeyBackend(QObject *parent)
    : HotkeyBackend(parent), m_conn(x11Connection())
{
    if (m_conn) {
        const xcb_setup_t *setup = xcb_get_setup(m_conn);
        m_root = xcb_setup_roots_iterator(setup).data->root;
    }
}

X11HotkeyBackend::~X11HotkeyBackend()
{
    unregisterAll();
    if (m_filterInstalled)
        QCoreApplication::instance()->removeNativeEventFilter(this);
}

void X11HotkeyBackend::registerAll(const QList<HotkeyBinding> &bindings)
{
    m_bindings = bindings;
    grabAll();
}

void X11HotkeyBackend::unregisterAll()
{
    if (m_conn) {
        for (const Grab &g : std::as_const(m_held)) {
            for (const quint32 mods : withLockVariants(g.modifiers))
                xcb_ungrab_key(m_conn, g.keycode, m_root, quint16(mods));
        }
        xcb_flush(m_conn);
    }
    m_held.clear();
    m_grabs.clear();
}

void X11HotkeyBackend::grabAll()
{
    unregisterAll();
    if (!m_conn) {
        for (const HotkeyBinding &b : std::as_const(m_bindings))
            emit registrationFailed(b.action, tr("No X11 connection"));
        return;
    }
    if (!m_filterInstalled) {
        QCoreApplication::instance()->installNativeEventFilter(this);
        m_filterInstalled = true;
    }

    const std::optional<X11KeyboardMap> map = readKeyboardMap(m_conn);
    for (const HotkeyBinding &b : std::as_const(m_bindings)) {
        const QKeySequence seq = HotkeyBindings::normalized(b.sequence);
        if (seq.isEmpty())
            continue;   // unbound on purpose
        const std::optional<X11Hotkey> hotkey = toX11Hotkey(seq);
        const std::optional<quint8> keycode =
            hotkey && map ? keycodeForKeysym(*map, hotkey->keysym) : std::nullopt;
        if (!keycode) {
            emit registrationFailed(b.action, tr("This key cannot be used as a global shortcut"));
            continue;
        }

        const Grab grab{*keycode, hotkey->modifiers};
        if (m_grabs.contains(grab)) {
            emit registrationFailed(b.action, tr("Already used by another Snim shortcut"));
            continue;
        }

        bool taken = false;
        QList<quint32> done;
        for (const quint32 mods : withLockVariants(grab.modifiers)) {
            xcb_void_cookie_t cookie = xcb_grab_key_checked(
                m_conn, 0, m_root, quint16(mods), *keycode, XCB_GRAB_MODE_ASYNC,
                XCB_GRAB_MODE_ASYNC);
            if (xcb_generic_error_t *error = xcb_request_check(m_conn, cookie)) {
                std::free(error);
                taken = true;
                break;
            }
            done.append(mods);
        }
        if (taken) {
            for (const quint32 mods : std::as_const(done))
                xcb_ungrab_key(m_conn, *keycode, m_root, quint16(mods));
            xcb_flush(m_conn);
            emit registrationFailed(b.action, tr("Already used by another application"));
            continue;
        }
        m_grabs.insert(grab, b.action);
        m_held.append(grab);
    }
}

bool X11HotkeyBackend::nativeEventFilter(const QByteArray &eventType, void *message, qintptr *)
{
    if (eventType != "xcb_generic_event_t" || !message)
        return false;
    const auto *event = static_cast<const xcb_generic_event_t *>(message);
    switch (event->response_type & 0x7f) {
    case XCB_KEY_PRESS:
    case XCB_KEY_RELEASE: {
        const auto *key = reinterpret_cast<const xcb_key_press_event_t *>(event);
        const auto it = m_grabs.constFind(Grab{key->detail, key->state & kX11RelevantMods});
        if (it == m_grabs.constEnd())
            return false;
        if ((event->response_type & 0x7f) == XCB_KEY_PRESS) {
            const HotkeyAction action = it.value();
            QMetaObject::invokeMethod(
                this, [this, action] { emit activated(action); }, Qt::QueuedConnection);
        }
        return true;
    }
    case XCB_MAPPING_NOTIFY: {
        const auto *mapping = reinterpret_cast<const xcb_mapping_notify_event_t *>(event);
        if (mapping->request == XCB_MAPPING_KEYBOARD) {
            // The layout changed: keycodes moved, so grab again.
            QMetaObject::invokeMethod(this, [this] { grabAll(); }, Qt::QueuedConnection);
        }
        return false;
    }
    default:
        return false;
    }
}

} // namespace Hotkeys

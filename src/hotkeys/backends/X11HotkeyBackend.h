#ifndef HOTKEYS_X11HOTKEYBACKEND_H
#define HOTKEYS_X11HOTKEYBACKEND_H

#include "hotkeys/HotkeyBackend.h"

#include <QAbstractNativeEventFilter>
#include <QHash>
#include <QList>

#include <optional>

struct xcb_connection_t;

namespace Hotkeys {

/**
 * Linux backend for any X11 session (Xfce, Cinnamon, MATE, ...): grabs each key on the
 * root window with XCB, once per CapsLock/NumLock combination so a lock never mutes a
 * hotkey. The app owns the exact key here, unlike the portal's preferred triggers.
 * A key another client holds fails alone (BadAccess), the rest still register.
 */
class X11HotkeyBackend : public HotkeyBackend, public QAbstractNativeEventFilter
{
    Q_OBJECT

public:
    explicit X11HotkeyBackend(QObject *parent = nullptr);
    ~X11HotkeyBackend() override;

    void registerAll(const QList<HotkeyBinding> &bindings) override;
    void unregisterAll() override;

    bool nativeEventFilter(const QByteArray &eventType, void *message, qintptr *result) override;

    // Whether this process is an X11 (xcb) Qt app, so there is a connection to grab on.
    [[nodiscard]] static bool isX11Session();

private:
    struct Grab {
        quint8 keycode;
        quint32 modifiers;   // relevant bits only
        bool operator==(const Grab &o) const
        {
            return keycode == o.keycode && modifiers == o.modifiers;
        }
    };
    friend size_t qHash(const Grab &g, size_t seed) noexcept
    {
        return qHash((quint32(g.keycode) << 16) | g.modifiers, seed);
    }

    void grabAll();

    xcb_connection_t *m_conn = nullptr;
    quint32 m_root = 0;
    QList<HotkeyBinding> m_bindings;
    QHash<Grab, HotkeyAction> m_grabs;
    QList<Grab> m_held;
    bool m_filterInstalled = false;
};

} // namespace Hotkeys

#endif // HOTKEYS_X11HOTKEYBACKEND_H

#ifndef HOTKEYS_X11KEYMAPPING_H
#define HOTKEYS_X11KEYMAPPING_H

#include <QKeySequence>
#include <QList>
#include <QtGlobal>

#include <optional>

namespace Hotkeys {

// X11 core modifier bits, as in a key event's state field and xcb_grab_key's modifiers.
inline constexpr quint32 kX11Shift = 0x01;
inline constexpr quint32 kX11Lock = 0x02;      // CapsLock
inline constexpr quint32 kX11Control = 0x04;
inline constexpr quint32 kX11Alt = 0x08;       // Mod1
inline constexpr quint32 kX11NumLock = 0x10;   // Mod2 on every common layout
inline constexpr quint32 kX11Super = 0x40;     // Mod4
// The modifiers that decide which binding fires; the lock bits never do.
inline constexpr quint32 kX11RelevantMods = kX11Shift | kX11Control | kX11Alt | kX11Super;

// What a grab needs: an X keysym plus a modifier mask.
struct X11Hotkey {
    quint32 keysym;
    quint32 modifiers;
};

// The server's keyboard mapping (xcb_get_keyboard_mapping): keysymsPerKeycode keysyms for
// each keycode from firstKeycode on. A plain struct so lookup is testable without X.
struct X11KeyboardMap {
    int firstKeycode = 8;
    int keysymsPerKeycode = 0;
    QList<quint32> keysyms;
};

/**
 * Translate a QKeySequence to a keysym and modifier mask. Pure and compiled everywhere.
 * Only the first chord counts. Qt's Meta is the Super key on X11. nullopt for an empty
 * sequence, a chord with no non-modifier key, or a key with no known keysym; the backend
 * reports all three as "cannot be registered".
 */
[[nodiscard]] std::optional<X11Hotkey> toX11Hotkey(const QKeySequence &seq);

// The keycode that produces keysym unshifted or shifted; nullopt when no key does.
[[nodiscard]] std::optional<quint8> keycodeForKeysym(const X11KeyboardMap &map, quint32 keysym);

// The four lock-bit variants of a modifier mask, each of which needs its own grab.
[[nodiscard]] QList<quint32> withLockVariants(quint32 modifiers);

} // namespace Hotkeys

#endif // HOTKEYS_X11KEYMAPPING_H

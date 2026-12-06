#include "hotkeys/X11KeyMapping.h"

namespace Hotkeys {

namespace {

struct NamedKey {
    int qtKey;
    quint32 keysym;
};

// Keys whose X keysym is not the Qt key code (Latin-1 printables are handled separately).
constexpr NamedKey kNamedKeys[] = {
    {Qt::Key_Escape, 0xff1b},   {Qt::Key_Tab, 0xff09},       {Qt::Key_Backspace, 0xff08},
    {Qt::Key_Return, 0xff0d},   {Qt::Key_Enter, 0xff8d},     {Qt::Key_Insert, 0xff63},
    {Qt::Key_Delete, 0xffff},   {Qt::Key_Pause, 0xff13},     {Qt::Key_Print, 0xff61},
    {Qt::Key_SysReq, 0xff15},   {Qt::Key_Home, 0xff50},      {Qt::Key_End, 0xff57},
    {Qt::Key_Left, 0xff51},     {Qt::Key_Up, 0xff52},        {Qt::Key_Right, 0xff53},
    {Qt::Key_Down, 0xff54},     {Qt::Key_PageUp, 0xff55},    {Qt::Key_PageDown, 0xff56},
    {Qt::Key_ScrollLock, 0xff14}, {Qt::Key_Menu, 0xff67},
};

std::optional<quint32> keysymForQtKey(int key)
{
    if (key >= Qt::Key_F1 && key <= Qt::Key_F35)
        return 0xffbeu + quint32(key - Qt::Key_F1);
    for (const NamedKey &named : kNamedKeys) {
        if (named.qtKey == key)
            return named.keysym;
    }
    // Latin-1 printables: X keysyms equal the character code, lowercase for letters.
    if (key >= Qt::Key_A && key <= Qt::Key_Z)
        return quint32(key - Qt::Key_A + 'a');
    if (key >= Qt::Key_Space && key <= Qt::Key_AsciiTilde)
        return quint32(key);
    return std::nullopt;
}

} // namespace

std::optional<X11Hotkey> toX11Hotkey(const QKeySequence &seq)
{
    if (seq.isEmpty())
        return std::nullopt;
    const QKeyCombination chord = seq[0];
    const std::optional<quint32> keysym = keysymForQtKey(int(chord.key()));
    if (!keysym)
        return std::nullopt;

    const Qt::KeyboardModifiers mods = chord.keyboardModifiers();
    quint32 mask = 0;
    if (mods.testFlag(Qt::ShiftModifier))
        mask |= kX11Shift;
    if (mods.testFlag(Qt::ControlModifier))
        mask |= kX11Control;
    if (mods.testFlag(Qt::AltModifier))
        mask |= kX11Alt;
    if (mods.testFlag(Qt::MetaModifier))
        mask |= kX11Super;
    return X11Hotkey{*keysym, mask};
}

std::optional<quint8> keycodeForKeysym(const X11KeyboardMap &map, quint32 keysym)
{
    const int per = map.keysymsPerKeycode;
    if (per <= 0)
        return std::nullopt;
    const int columns = per < 2 ? per : 2;   // unshifted and shifted of the first group
    const int count = int(map.keysyms.size()) / per;
    for (int i = 0; i < count; ++i) {
        for (int c = 0; c < columns; ++c) {
            if (map.keysyms.at(i * per + c) == keysym) {
                const int code = map.firstKeycode + i;
                if (code >= 8 && code <= 255)
                    return quint8(code);
            }
        }
    }
    return std::nullopt;
}

QList<quint32> withLockVariants(quint32 modifiers)
{
    return {modifiers, modifiers | kX11Lock, modifiers | kX11NumLock,
            modifiers | kX11Lock | kX11NumLock};
}

} // namespace Hotkeys

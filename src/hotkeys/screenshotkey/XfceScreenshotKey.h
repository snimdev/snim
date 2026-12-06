#ifndef HOTKEYS_XFCESCREENSHOTKEY_H
#define HOTKEYS_XFCESCREENSHOTKEY_H

#include "hotkeys/ScreenshotKey.h"

#include <QElapsedTimer>
#include <QString>
#include <QStringList>

#include <functional>
#include <optional>

namespace Hotkeys {

/**
 * Xfce binds Print to a command (xfce4-screenshooter) in the xfce4-keyboard-shortcuts
 * xfconf channel, property /commands/custom/Print. release() resets that property and
 * keeps its command as the memento; Snim's own X11 key grab then holds the key
 * (Automatic). restore() writes the command back.
 */
class XfceScreenshotKey : public ScreenshotKey
{
public:
    // Runs `xfconf-query <args>` and returns its standard output; nullopt when it failed
    // (also what a missing property looks like).
    using Xfconf = std::function<std::optional<QString>(const QStringList &args)>;

    explicit XfceScreenshotKey(Xfconf xfconf = &XfceScreenshotKey::runXfconf);

    [[nodiscard]] Support support() const override { return Support::Automatic; }
    [[nodiscard]] QString keyName() const override;
    [[nodiscard]] QString ownerName() const override;
    [[nodiscard]] QString holderOf(const QKeySequence &seq) const override;
    [[nodiscard]] QList<HotkeyBinding> preset() const override;

    Result release() override;
    Result restore(const QString &memento) override;

    // The real runner: xfconf-query from PATH with a short timeout; refuses in test mode.
    static std::optional<QString> runXfconf(const QStringList &args);

private:
    [[nodiscard]] std::optional<QString> printCommand() const;

    Xfconf m_xfconf;
    mutable std::optional<QString> m_cache;
    mutable QElapsedTimer m_cacheAge;
};

} // namespace Hotkeys

#endif // HOTKEYS_XFCESCREENSHOTKEY_H

#include "hotkeys/screenshotkey/XfceScreenshotKey.h"

#include "hotkeys/HotkeyBindings.h"

#include <QProcess>
#include <QStandardPaths>

namespace Hotkeys {

namespace {

constexpr int kTimeoutMs = 3000;
constexpr qint64 kCacheMs = 2000;
const QString kChannel = QStringLiteral("xfce4-keyboard-shortcuts");
const QString kPrintProperty = QStringLiteral("/commands/custom/Print");

QStringList base(const QString &property)
{
    return {QStringLiteral("-c"), kChannel, QStringLiteral("-p"), property};
}

} // namespace

XfceScreenshotKey::XfceScreenshotKey(Xfconf xfconf) : m_xfconf(std::move(xfconf)) {}

QString XfceScreenshotKey::keyName() const
{
    return tr("Print Screen");
}

QString XfceScreenshotKey::ownerName() const
{
    return tr("Xfce");
}

QList<HotkeyBinding> XfceScreenshotKey::preset() const
{
    return screenshotKeyPreset(HotkeyPlatform::Linux);
}

std::optional<QString> XfceScreenshotKey::printCommand() const
{
    if (!m_cacheAge.isValid() || m_cacheAge.hasExpired(kCacheMs)) {
        const std::optional<QString> text = m_xfconf(base(kPrintProperty));
        m_cache = text ? std::optional<QString>(text->trimmed()) : std::nullopt;
        m_cacheAge.start();
    }
    return m_cache;
}

QString XfceScreenshotKey::holderOf(const QKeySequence &seq) const
{
    if (HotkeyBindings::normalized(seq) != QKeySequence(Qt::Key_Print))
        return {};
    const std::optional<QString> command = printCommand();
    return command && !command->isEmpty() ? ownerName() : QString();
}

ScreenshotKey::Result XfceScreenshotKey::release()
{
    m_cacheAge.invalidate();
    // xfsettingsd only honours custom bindings when override is on; otherwise the
    // default Print would stay, and resetting ours would free nothing.
    const std::optional<QString> override = m_xfconf(base(QStringLiteral("/commands/custom/override")));
    if (!override || override->trimmed() != QStringLiteral("true"))
        return {false, {}, tr("Xfce is not set up for Snim to change its screenshot shortcut.")};

    // A missing property is fine: nothing custom holds Print, the memento is empty.
    const QString before = m_xfconf(base(kPrintProperty)).value_or(QString()).trimmed();
    if (!before.isEmpty() && !m_xfconf(QStringList{} << base(kPrintProperty) << QStringLiteral("-r")))
        return {false, {}, tr("Xfce did not let Snim change its screenshot shortcut.")};
    return {true, before, {}};
}

ScreenshotKey::Result XfceScreenshotKey::restore(const QString &memento)
{
    m_cacheAge.invalidate();
    const QString command = memento.trimmed();
    if (command.isEmpty())
        return {true, {}, {}};   // nothing was bound to Print before
    const QStringList args = QStringList{} << base(kPrintProperty)
                                           << QStringLiteral("-n") << QStringLiteral("-t")
                                           << QStringLiteral("string") << QStringLiteral("-s")
                                           << command;
    if (!m_xfconf(args))
        return {false, {}, tr("Xfce did not let Snim change its screenshot shortcut.")};
    return {true, {},
            tr("If Snim's Capture Area still uses Print Screen, change it in Settings > Hotkeys.")};
}

std::optional<QString> XfceScreenshotKey::runXfconf(const QStringList &args)
{
    // Tests run on developers' own desktops: never their real settings.
    if (QStandardPaths::isTestModeEnabled())
        return std::nullopt;
    const QString program = QStandardPaths::findExecutable(QStringLiteral("xfconf-query"));
    if (program.isEmpty())
        return std::nullopt;

    QProcess process;
    process.start(program, args);
    if (!process.waitForFinished(kTimeoutMs)) {
        process.kill();
        process.waitForFinished();
        return std::nullopt;
    }
    if (process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0)
        return std::nullopt;
    return QString::fromUtf8(process.readAllStandardOutput());
}

} // namespace Hotkeys

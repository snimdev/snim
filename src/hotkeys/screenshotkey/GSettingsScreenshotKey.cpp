#include "hotkeys/screenshotkey/GSettingsScreenshotKey.h"

#include "hotkeys/HotkeyBindings.h"

namespace Hotkeys {

namespace {

constexpr qint64 kCacheMs = 2000;
const QString kPrint = QStringLiteral("Print");

} // namespace

GSettingsScreenshotKey::Spec GSettingsScreenshotKey::cinnamon()
{
    return {QStringLiteral("org.cinnamon.desktop.keybindings.media-keys"),
            QStringLiteral("screenshot"), ValueKind::List, QStringLiteral("['Print']"),
            QStringLiteral("Cinnamon")};
}

GSettingsScreenshotKey::Spec GSettingsScreenshotKey::mate()
{
    return {QStringLiteral("org.mate.Marco.global-keybindings"), QStringLiteral("screenshot"),
            ValueKind::String, QStringLiteral("'Print'"), QStringLiteral("MATE")};
}

GSettingsScreenshotKey::GSettingsScreenshotKey(Spec spec, GSettings gsettings)
    : m_spec(std::move(spec)), m_gsettings(std::move(gsettings))
{
}

QString GSettingsScreenshotKey::keyName() const
{
    return tr("Print Screen");
}

QList<HotkeyBinding> GSettingsScreenshotKey::preset() const
{
    return screenshotKeyPreset(HotkeyPlatform::Linux);
}

bool GSettingsScreenshotKey::holdsPrint(const QString &text) const
{
    if (m_spec.kind == ValueKind::List) {
        const std::optional<QStringList> list = parseGSettingsList(text);
        return list && list->contains(kPrint);
    }
    return text.trimmed() == QStringLiteral("'Print'");
}

QString GSettingsScreenshotKey::withoutPrint(const QString &text) const
{
    if (m_spec.kind == ValueKind::List) {
        QStringList list = parseGSettingsList(text).value_or(QStringList());
        list.removeAll(kPrint);
        return formatGSettingsList(list);
    }
    return QStringLiteral("'disabled'");
}

std::optional<QString> GSettingsScreenshotKey::read() const
{
    if (!m_cacheAge.isValid() || m_cacheAge.hasExpired(kCacheMs)) {
        m_cache = m_gsettings({QStringLiteral("get"), m_spec.schema, m_spec.key});
        m_cacheAge.start();
    }
    return m_cache;
}

QString GSettingsScreenshotKey::holderOf(const QKeySequence &seq) const
{
    if (HotkeyBindings::normalized(seq) != QKeySequence(Qt::Key_Print))
        return {};
    const std::optional<QString> text = read();
    return text && holdsPrint(*text) ? m_spec.owner : QString();
}

ScreenshotKey::Result GSettingsScreenshotKey::release()
{
    m_cacheAge.invalidate();
    const std::optional<QString> before = m_gsettings({QStringLiteral("get"), m_spec.schema, m_spec.key});
    if (!before || (m_spec.kind == ValueKind::List && !parseGSettingsList(*before)))
        return {false, {}, tr("Snim could not read %1's screenshot shortcut.").arg(m_spec.owner)};
    if (!m_gsettings({QStringLiteral("set"), m_spec.schema, m_spec.key, withoutPrint(*before)}))
        return {false, {}, tr("%1 did not let Snim change its screenshot shortcut.").arg(m_spec.owner)};
    return {true, before->trimmed(), {}};
}

ScreenshotKey::Result GSettingsScreenshotKey::restore(const QString &memento)
{
    m_cacheAge.invalidate();
    // An empty or unreadable memento falls back to the desktop's default, which is Print.
    const QString value = memento.trimmed();
    const bool useDefault = value.isEmpty() || value == m_spec.defaultValue
                            || (m_spec.kind == ValueKind::List && !parseGSettingsList(value));
    const QStringList args = useDefault
        ? QStringList{QStringLiteral("reset"), m_spec.schema, m_spec.key}
        : QStringList{QStringLiteral("set"), m_spec.schema, m_spec.key, value};
    if (!m_gsettings(args))
        return {false, {}, tr("%1 did not let Snim change its screenshot shortcut.").arg(m_spec.owner)};
    return {true, {},
            tr("If Snim's Capture Area still uses Print Screen, change it in Settings > Hotkeys.")};
}

} // namespace Hotkeys

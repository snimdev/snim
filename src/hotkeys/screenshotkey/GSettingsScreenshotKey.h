#ifndef HOTKEYS_GSETTINGSSCREENSHOTKEY_H
#define HOTKEYS_GSETTINGSSCREENSHOTKEY_H

#include "hotkeys/ScreenshotKey.h"
#include "hotkeys/screenshotkey/GnomeScreenshotKey.h"

#include <QElapsedTimer>
#include <QString>
#include <QStringList>

#include <functional>
#include <optional>

namespace Hotkeys {

/**
 * Print is a gsettings key on Cinnamon (list of accelerators) and MATE (one accelerator,
 * "disabled" when off). release() takes Print out; Snim's own X11 key grab then holds
 * it, so nothing is left for the user to do (Automatic). The memento is the previous
 * value as gsettings printed it.
 */
class GSettingsScreenshotKey : public ScreenshotKey
{
public:
    enum class ValueKind { List, String };

    struct Spec {
        QString schema;
        QString key;
        ValueKind kind;
        QString defaultValue;   // gsettings text of the default, compared to the memento
        QString owner;          // "Cinnamon"
    };

    using GSettings = GnomeScreenshotKey::GSettings;

    explicit GSettingsScreenshotKey(Spec spec,
                                    GSettings gsettings = &GnomeScreenshotKey::runGSettings);

    static Spec cinnamon();
    static Spec mate();

    [[nodiscard]] Support support() const override { return Support::Automatic; }
    [[nodiscard]] QString keyName() const override;
    [[nodiscard]] QString ownerName() const override { return m_spec.owner; }
    [[nodiscard]] QString holderOf(const QKeySequence &seq) const override;
    [[nodiscard]] QList<HotkeyBinding> preset() const override;

    Result release() override;
    Result restore(const QString &memento) override;

private:
    [[nodiscard]] bool holdsPrint(const QString &text) const;
    [[nodiscard]] QString withoutPrint(const QString &text) const;
    [[nodiscard]] std::optional<QString> read() const;

    Spec m_spec;
    GSettings m_gsettings;
    mutable std::optional<QString> m_cache;
    mutable QElapsedTimer m_cacheAge;
};

} // namespace Hotkeys

#endif // HOTKEYS_GSETTINGSSCREENSHOTKEY_H

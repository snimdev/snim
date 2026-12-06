#include "hotkeys/ScreenshotKey.h"

#include "core/Desktop.h"

namespace Hotkeys {

ScreenshotKeyKind chooseScreenshotKey(HotkeyPlatform platform, const QString &currentDesktop,
                                      bool portalAvailable, bool x11Hotkeys)
{
    switch (platform) {
    case HotkeyPlatform::Windows: return ScreenshotKeyKind::Windows;
    case HotkeyPlatform::Mac:     return ScreenshotKeyKind::Mac;
    case HotkeyPlatform::Linux:   break;
    }

    // Snim's own X11 grabs hold the key once the desktop lets go of it.
    if (x11Hotkeys) {
        if (Core::desktopIs(currentDesktop, QStringLiteral("XFCE")))
            return ScreenshotKeyKind::Xfce;
        if (Core::desktopIs(currentDesktop, QStringLiteral("X-Cinnamon")))
            return ScreenshotKeyKind::Cinnamon;
        if (Core::desktopIs(currentDesktop, QStringLiteral("MATE")))
            return ScreenshotKeyKind::Mate;
    }
    // Without the GlobalShortcuts portal Snim has no hotkeys to put on the key.
    if (!portalAvailable)
        return ScreenshotKeyKind::Unsupported;
    if (Core::desktopIs(currentDesktop, QStringLiteral("KDE")))
        return ScreenshotKeyKind::Kde;
    if (Core::desktopIs(currentDesktop, QStringLiteral("GNOME")))
        return ScreenshotKeyKind::Gnome;
    return ScreenshotKeyKind::Unsupported;
}

QList<HotkeyBinding> screenshotKeyPreset(HotkeyPlatform platform)
{
    if (platform == HotkeyPlatform::Mac) {
        return {
            {HotkeyAction::CaptureArea, QKeySequence(QStringLiteral("Ctrl+Shift+4"))},
            {HotkeyAction::CaptureFullScreen, QKeySequence(QStringLiteral("Ctrl+Shift+3"))},
            {HotkeyAction::RecordArea, QKeySequence(QStringLiteral("Ctrl+Shift+5"))},
        };
    }
    return {{HotkeyAction::CaptureArea, QKeySequence(QStringLiteral("Print"))}};
}

bool screenshotKeyOfferApplicable(ScreenshotKey::Support support, bool swapped, bool dismissed,
                                  bool presetCustomized)
{
    return support == ScreenshotKey::Support::Automatic && !swapped && !dismissed
           && !presetCustomized;
}

} // namespace Hotkeys

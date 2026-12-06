#include "hotkeys/ScreenshotKeyFactory.h"

#include "hotkeys/HotkeyBackendFactory.h"
#include "hotkeys/screenshotkey/GnomeScreenshotKey.h"
#include "hotkeys/screenshotkey/GSettingsScreenshotKey.h"
#include "hotkeys/screenshotkey/MacScreenshotKey.h"
#include "hotkeys/screenshotkey/UnsupportedScreenshotKey.h"

#include <QtGlobal>

#ifdef Q_OS_WIN
#include "hotkeys/screenshotkey/WindowsScreenshotKey.h"
#endif
#ifdef Q_OS_LINUX
#include "hotkeys/screenshotkey/KdeScreenshotKey.h"
#include "hotkeys/screenshotkey/XfceScreenshotKey.h"
#endif

namespace Hotkeys {

std::unique_ptr<ScreenshotKey> ScreenshotKeyFactory::create()
{
    // The portal answer is the one the hotkey backend was chosen by (cached for the run).
    const ScreenshotKeyKind kind =
        chooseScreenshotKey(hostHotkeyPlatform(), qEnvironmentVariable("XDG_CURRENT_DESKTOP"),
                            HotkeyBackendFactory::isAvailable(),
                            activeLinuxBackend() == LinuxHotkeyBackend::X11);
    switch (kind) {
    case ScreenshotKeyKind::Windows:
#ifdef Q_OS_WIN
        return std::make_unique<WindowsScreenshotKey>();
#else
        break;
#endif
    case ScreenshotKeyKind::Kde:
#ifdef Q_OS_LINUX
        return std::make_unique<KdeScreenshotKey>();
#else
        break;
#endif
    case ScreenshotKeyKind::Mac:
#ifdef Q_OS_MACOS
        return std::make_unique<MacScreenshotKey>(macSymbolicPrefs());
#else
        break;
#endif
    case ScreenshotKeyKind::Xfce:
#ifdef Q_OS_LINUX
        return std::make_unique<XfceScreenshotKey>();
#else
        break;
#endif
    case ScreenshotKeyKind::Cinnamon:
        return std::make_unique<GSettingsScreenshotKey>(GSettingsScreenshotKey::cinnamon());
    case ScreenshotKeyKind::Mate:
        return std::make_unique<GSettingsScreenshotKey>(GSettingsScreenshotKey::mate());
    case ScreenshotKeyKind::Gnome:
        return std::make_unique<GnomeScreenshotKey>();
    case ScreenshotKeyKind::Unsupported:
        break;
    }
    return std::make_unique<UnsupportedScreenshotKey>();
}

} // namespace Hotkeys

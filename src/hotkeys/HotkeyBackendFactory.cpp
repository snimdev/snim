#include "hotkeys/HotkeyBackendFactory.h"

#include <QtGlobal>

#include "hotkeys/backends/StubHotkeyBackend.h"
#ifdef SNIM_HAVE_MAC_HOTKEYS
#include "hotkeys/backends/MacHotkeyBackend.h"
#elif defined(SNIM_HAVE_WIN_HOTKEYS)
#include "hotkeys/backends/WindowsHotkeyBackend.h"
#elif defined(Q_OS_LINUX)
#include "hotkeys/backends/PortalHotkeyBackend.h"
#ifdef SNIM_HAVE_X11_HOTKEYS
#include "hotkeys/backends/X11HotkeyBackend.h"
#endif
#endif

namespace Hotkeys {

std::unique_ptr<HotkeyBackend> HotkeyBackendFactory::create(QObject *parent)
{
#ifdef SNIM_HAVE_MAC_HOTKEYS
    return std::make_unique<MacHotkeyBackend>(parent);
#elif defined(SNIM_HAVE_WIN_HOTKEYS)
    return std::make_unique<WindowsHotkeyBackend>(parent);
#elif defined(Q_OS_LINUX)
    switch (activeLinuxBackend()) {
    case LinuxHotkeyBackend::Portal:
        return std::make_unique<PortalHotkeyBackend>(parent);
    case LinuxHotkeyBackend::X11:
#ifdef SNIM_HAVE_X11_HOTKEYS
        return std::make_unique<X11HotkeyBackend>(parent);
#else
        break;
#endif
    case LinuxHotkeyBackend::None:
        break;
    }
    return std::make_unique<StubHotkeyBackend>(parent);
#else
    return std::make_unique<StubHotkeyBackend>(parent);
#endif
}

bool HotkeyBackendFactory::isAvailable()
{
#ifdef SNIM_HAVE_MAC_HOTKEYS
    return true;
#elif defined(SNIM_HAVE_WIN_HOTKEYS)
    return true;
#elif defined(Q_OS_LINUX)
    return activeLinuxBackend() != LinuxHotkeyBackend::None;
#else
    return false;
#endif
}

bool HotkeyBackendFactory::userConfiguresKeys()
{
#if defined(SNIM_HAVE_MAC_HOTKEYS) || defined(SNIM_HAVE_WIN_HOTKEYS)
    return true;
#elif defined(Q_OS_LINUX)
    return activeLinuxBackend() == LinuxHotkeyBackend::X11;
#else
    return false;
#endif
}

LinuxHotkeyBackend chooseLinuxBackend(bool portalAvailable, bool x11Session, bool x11Built)
{
    // The portal first: where a desktop offers it, it is the sanctioned route.
    if (portalAvailable)
        return LinuxHotkeyBackend::Portal;
    if (x11Session && x11Built)
        return LinuxHotkeyBackend::X11;
    return LinuxHotkeyBackend::None;
}

LinuxHotkeyBackend activeLinuxBackend()
{
#ifdef Q_OS_LINUX
    // Side-effect-free probes; no session is created. Asked once: the app picks its
    // backend at startup and keeps it, even if the portal only comes up later.
    static const LinuxHotkeyBackend chosen = [] {
#ifdef SNIM_HAVE_X11_HOTKEYS
        const bool x11 = X11HotkeyBackend::isX11Session();
        const bool built = true;
#else
        const bool x11 = false;
        const bool built = false;
#endif
        return chooseLinuxBackend(PortalHotkeyBackend::isPortalAvailable(), x11, built);
    }();
    return chosen;
#else
    return LinuxHotkeyBackend::None;
#endif
}

} // namespace Hotkeys

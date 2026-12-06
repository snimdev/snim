#ifndef HOTKEYS_HOTKEYBACKENDFACTORY_H
#define HOTKEYS_HOTKEYBACKENDFACTORY_H

#include "hotkeys/HotkeyBackend.h"

#include <memory>

namespace Hotkeys {

/**
 * Creates the global-hotkey backend for the current system. The ladder is compile-time
 * per OS (plus the portal probe on Linux), with StubHotkeyBackend as the universal fallback.
 *
 * isAvailable() and userConfiguresKeys() answer for what create() returns without
 * constructing anything - no Carbon handler installed, no portal session opened -
 * so the settings dialog can describe the platform.
 */
// Which Linux backend a session gets.
enum class LinuxHotkeyBackend { Portal, X11, None };

// Pure: the portal when the desktop has it, else X11 key grabs on an X11 (xcb) session
// of a build that has them, else none.
[[nodiscard]] LinuxHotkeyBackend chooseLinuxBackend(bool portalAvailable, bool x11Session,
                                                    bool x11Built);
// The choice for this process, probed once and kept for the run.
[[nodiscard]] LinuxHotkeyBackend activeLinuxBackend();

class HotkeyBackendFactory
{
public:
    [[nodiscard]] static std::unique_ptr<HotkeyBackend> create(QObject *parent = nullptr);
    // Whether create() yields a real backend. The first answer holds for the run, so the
    // settings describe the backend the app actually got.
    [[nodiscard]] static bool isAvailable();
    // Configured sequences ARE the real bindings; false on the Linux portal, where the
    // desktop owns the keys and ours are only preferred triggers (true for X11 grabs).
    [[nodiscard]] static bool userConfiguresKeys();

private:
    HotkeyBackendFactory() = default;   // Static class
};

} // namespace Hotkeys

#endif // HOTKEYS_HOTKEYBACKENDFACTORY_H

#pragma once
#include <windows.h>

namespace clipshot {

// Show the modal settings dialog. On Save it validates the hotkey, persists the
// config (INI) and applies the autostart setting. Returns true if the user
// saved (so the caller can reload config + re-register the hotkey), false on
// cancel. `hInst` is the app instance that owns the dialog resource.
bool ShowSettingsDialog(HWND owner, HINSTANCE hInst);

} // namespace clipshot

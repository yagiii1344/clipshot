#pragma once
#include <windows.h>

namespace clipshot {

// Context-menu command IDs (returned by ShowTrayMenu).
enum TrayCommand : UINT {
    kCmdSettings = 1001,
    kCmdFolder   = 1002,
    kCmdReload   = 1003,
    kCmdExit     = 1004,
};

// Add the tray icon. `callbackMsg` is the window message the shell posts for
// mouse events on the icon. Returns false on failure.
bool AddTrayIcon(HWND hwnd, UINT callbackMsg, UINT iconId, const wchar_t* tooltip);

void RemoveTrayIcon(HWND hwnd, UINT iconId);

// Show the right-click context menu at the cursor. Returns the chosen
// TrayCommand, or 0 if dismissed.
UINT ShowTrayMenu(HWND hwnd);

} // namespace clipshot

#pragma once
#include <string>
#include <windows.h>

namespace clipshot {

// Parse a hotkey string like "Ctrl+Alt+V" / "Ctrl+Shift+F2" into RegisterHotKey
// modifiers (MOD_*) and a virtual-key code. Returns false if no main key found.
bool ParseHotkey(const std::wstring& spec, UINT& mods, UINT& vk);

// Parse `spec` and register it as hotkey `id` on `hwnd`. The caller should
// UnregisterHotKey(hwnd, id) first if replacing an existing binding. Returns
// false on parse or registration failure.
bool RegisterHotkeyFromString(HWND hwnd, int id, const std::wstring& spec);

} // namespace clipshot

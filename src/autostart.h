#pragma once

namespace clipshot {

// Autostart is backed by the HKCU "...\CurrentVersion\Run" registry value
// "clipshot", pointing at this executable. Per-user, no elevation needed.

// True if the Run value for clipshot is currently present.
bool IsAutostartEnabled();

// Enable (write the Run value with this exe's path) or disable (delete it).
// Returns false on registry failure.
bool SetAutostart(bool enable);

} // namespace clipshot

#pragma once
#include <string>

namespace clipshot {

// How the saved file path is handed back after a capture.
enum class PasteMode { AutoPaste, ClipboardOnly };

struct Config {
    std::wstring hotkey;          // e.g. L"Ctrl+Alt+V"
    std::wstring targetFolder;    // env-expanded absolute path after LoadConfig()
    std::wstring filenamePattern; // e.g. L"screenshot_{seq:04}.png"
    PasteMode    pasteMode = PasteMode::AutoPaste;
};

// %APPDATA%\clipshot\clipshot.ini ; ensures the clipshot folder exists.
std::wstring ConfigFilePath();

// Built-in defaults (used to seed a fresh INI and to fill any missing key).
Config DefaultConfig();

// Reads the INI (writing a default one first if absent), expands env vars in
// targetFolder, and fills missing keys from DefaultConfig().
Config LoadConfig();

// Writes all keys back to the INI. Returns false on failure.
bool SaveConfig(const Config& cfg);

} // namespace clipshot

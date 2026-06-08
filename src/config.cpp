#include "config.h"

#include <windows.h>
#include <shlobj.h>        // SHGetKnownFolderPath
#include <knownfolders.h>  // FOLDERID_*

namespace clipshot {
namespace {

constexpr wchar_t kSection[] = L"clipshot";

std::wstring KnownFolder(REFKNOWNFOLDERID id) {
    PWSTR p = nullptr;
    std::wstring result;
    if (SUCCEEDED(SHGetKnownFolderPath(id, 0, nullptr, &p)) && p) {
        result = p;
    }
    if (p) CoTaskMemFree(p);
    return result;
}

// Expand %VAR% references; returns the input unchanged on failure.
std::wstring ExpandEnv(const std::wstring& in) {
    if (in.empty()) return in;
    DWORD n = ExpandEnvironmentStringsW(in.c_str(), nullptr, 0);
    if (n == 0) return in;
    std::wstring out(n, L'\0');
    DWORD w = ExpandEnvironmentStringsW(in.c_str(), &out[0], n);
    if (w == 0) return in;
    out.resize(w - 1); // returned count includes the terminating null
    return out;
}

std::wstring ReadKey(const std::wstring& iniPath, const wchar_t* key,
                     const std::wstring& fallback) {
    wchar_t buf[1024];
    DWORD n = GetPrivateProfileStringW(kSection, key, fallback.c_str(),
                                       buf, ARRAYSIZE(buf), iniPath.c_str());
    return std::wstring(buf, n);
}

} // namespace

std::wstring ConfigFilePath() {
    std::wstring dir = KnownFolder(FOLDERID_RoamingAppData);
    if (dir.empty()) dir = L".";
    dir += L"\\clipshot";
    CreateDirectoryW(dir.c_str(), nullptr); // harmless if it already exists
    return dir + L"\\clipshot.ini";
}

Config DefaultConfig() {
    Config c;
    c.hotkey = L"Ctrl+Alt+V";
    std::wstring pics = KnownFolder(FOLDERID_Pictures);
    c.targetFolder = (pics.empty() ? std::wstring(L".") : pics) + L"\\clipshot";
    c.filenamePattern = L"screenshot_{seq:04}.png";
    c.pasteMode = PasteMode::AutoPaste;
    return c;
}

Config LoadConfig() {
    const std::wstring ini = ConfigFilePath();
    const Config def = DefaultConfig();

    // Seed a default INI on first run so the user has something to edit.
    if (GetFileAttributesW(ini.c_str()) == INVALID_FILE_ATTRIBUTES) {
        SaveConfig(def);
    }

    Config c;
    c.hotkey          = ReadKey(ini, L"hotkey", def.hotkey);
    c.targetFolder    = ExpandEnv(ReadKey(ini, L"targetFolder", def.targetFolder));
    c.filenamePattern = ReadKey(ini, L"filenamePattern", def.filenamePattern);
    const std::wstring mode = ReadKey(ini, L"pasteMode", L"autopaste");
    c.pasteMode = (mode == L"clipboard") ? PasteMode::ClipboardOnly
                                         : PasteMode::AutoPaste;
    return c;
}

bool SaveConfig(const Config& cfg) {
    const std::wstring ini = ConfigFilePath();
    auto put = [&](const wchar_t* k, const std::wstring& v) {
        return WritePrivateProfileStringW(kSection, k, v.c_str(), ini.c_str()) != 0;
    };
    bool ok = true;
    ok &= put(L"hotkey", cfg.hotkey);
    ok &= put(L"targetFolder", cfg.targetFolder);
    ok &= put(L"filenamePattern", cfg.filenamePattern);
    ok &= put(L"pasteMode",
              cfg.pasteMode == PasteMode::ClipboardOnly ? L"clipboard" : L"autopaste");
    return ok;
}

} // namespace clipshot

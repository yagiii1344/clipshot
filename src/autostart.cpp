#include "autostart.h"

#include <windows.h>
#include <shlobj.h>        // SHGetKnownFolderPath, SHCreateDirectoryEx
#include <knownfolders.h>  // FOLDERID_LocalAppData
#include <string>

namespace clipshot {
namespace {

constexpr wchar_t kRunKey[]    = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
constexpr wchar_t kValueName[] = L"clipshot";

std::wstring CurrentExePath() {
    wchar_t path[MAX_PATH];
    const DWORD n = GetModuleFileNameW(nullptr, path, MAX_PATH);
    return (n > 0 && n < MAX_PATH) ? std::wstring(path, n) : std::wstring();
}

// %LOCALAPPDATA%\clipshot — a stable home for the autostart copy. Executables
// live in Local (not Roaming) because they are machine-specific.
std::wstring InstallDir() {
    PWSTR p = nullptr;
    std::wstring dir;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &p)) && p)
        dir = p;
    if (p) CoTaskMemFree(p);
    return dir.empty() ? std::wstring() : dir + L"\\clipshot";
}

std::wstring InstalledExePath() {
    const std::wstring dir = InstallDir();
    return dir.empty() ? std::wstring() : dir + L"\\clipshot.exe";
}

bool WriteRunValue(const std::wstring& exePath) {
    HKEY key;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, kRunKey, 0, KEY_SET_VALUE, &key) != ERROR_SUCCESS)
        return false;
    // Quote so a space in the path can't break the Run command.
    const std::wstring quoted = L"\"" + exePath + L"\"";
    const LONG r = RegSetValueExW(
        key, kValueName, 0, REG_SZ,
        reinterpret_cast<const BYTE*>(quoted.c_str()),
        static_cast<DWORD>((quoted.size() + 1) * sizeof(wchar_t)));
    RegCloseKey(key);
    return r == ERROR_SUCCESS;
}

} // namespace

bool IsAutostartEnabled() {
    HKEY key;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, kRunKey, 0, KEY_QUERY_VALUE, &key) != ERROR_SUCCESS)
        return false;
    DWORD type = 0;
    const LONG r = RegQueryValueExW(key, kValueName, nullptr, &type, nullptr, nullptr);
    RegCloseKey(key);
    return r == ERROR_SUCCESS && (type == REG_SZ || type == REG_EXPAND_SZ);
}

bool SetAutostart(bool enable) {
    if (!enable) {
        HKEY key;
        if (RegOpenKeyExW(HKEY_CURRENT_USER, kRunKey, 0, KEY_SET_VALUE, &key) != ERROR_SUCCESS)
            return false;
        const LONG r = RegDeleteValueW(key, kValueName);
        RegCloseKey(key);
        return (r == ERROR_SUCCESS || r == ERROR_FILE_NOT_FOUND);
    }

    // Enable: install a stable copy under %LOCALAPPDATA%\clipshot and register
    // that, so autostart survives cleaning or rebuilding the build folder.
    const std::wstring src = CurrentExePath();
    const std::wstring installed = InstalledExePath();
    if (src.empty() || installed.empty()) return false;

    SHCreateDirectoryExW(nullptr, InstallDir().c_str(), nullptr); // ignore "exists"

    std::wstring target = installed;
    if (_wcsicmp(src.c_str(), installed.c_str()) != 0) {
        // Refresh the installed copy from the running exe. If that fails (e.g.
        // the install copy is locked because it is the one running), fall back
        // to registering the current path so autostart points at a real exe.
        if (!CopyFileW(src.c_str(), installed.c_str(), FALSE)) {
            target = src;
        }
    }
    return WriteRunValue(target);
}

} // namespace clipshot

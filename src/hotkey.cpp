#include "hotkey.h"

#include <cwctype>
#include <cstdlib>

namespace clipshot {
namespace {

std::wstring Trim(const std::wstring& s) {
    const size_t a = s.find_first_not_of(L" \t");
    if (a == std::wstring::npos) return L"";
    const size_t b = s.find_last_not_of(L" \t");
    return s.substr(a, b - a + 1);
}

std::wstring Lower(std::wstring s) {
    for (wchar_t& c : s) c = static_cast<wchar_t>(towlower(c));
    return s;
}

// Map a single key token (already trimmed) to a virtual-key code.
bool KeyToVk(const std::wstring& keyRaw, UINT& vk) {
    const std::wstring key = Trim(keyRaw);
    if (key.empty()) return false;

    if (key.size() == 1) {
        const wchar_t c = static_cast<wchar_t>(towupper(key[0]));
        if ((c >= L'A' && c <= L'Z') || (c >= L'0' && c <= L'9')) {
            vk = static_cast<UINT>(c); // VK codes for A-Z/0-9 equal their ASCII
            return true;
        }
    }

    const std::wstring k = Lower(key);
    if (k.size() >= 2 && k[0] == L'f') {           // F1..F24
        bool digits = true;
        for (size_t i = 1; i < k.size(); ++i)
            if (k[i] < L'0' || k[i] > L'9') { digits = false; break; }
        if (digits) {
            const int n = _wtoi(k.c_str() + 1);
            if (n >= 1 && n <= 24) { vk = VK_F1 + (n - 1); return true; }
        }
    }
    if (k == L"space")                    { vk = VK_SPACE;  return true; }
    if (k == L"enter" || k == L"return")  { vk = VK_RETURN; return true; }
    if (k == L"tab")                      { vk = VK_TAB;    return true; }
    if (k == L"insert" || k == L"ins")    { vk = VK_INSERT; return true; }
    if (k == L"delete" || k == L"del")    { vk = VK_DELETE; return true; }
    if (k == L"home")                     { vk = VK_HOME;   return true; }
    if (k == L"end")                      { vk = VK_END;    return true; }
    if (k == L"pageup"   || k == L"pgup") { vk = VK_PRIOR;  return true; }
    if (k == L"pagedown" || k == L"pgdn") { vk = VK_NEXT;   return true; }
    return false;
}

} // namespace

bool ParseHotkey(const std::wstring& spec, UINT& mods, UINT& vk) {
    mods = 0;
    vk = 0;
    bool haveKey = false;

    size_t start = 0;
    while (start <= spec.size()) {
        const size_t plus = spec.find(L'+', start);
        const size_t len = (plus == std::wstring::npos) ? std::wstring::npos
                                                         : plus - start;
        const std::wstring tok = Trim(spec.substr(start, len));
        if (!tok.empty()) {
            const std::wstring low = Lower(tok);
            if      (low == L"ctrl"  || low == L"control") mods |= MOD_CONTROL;
            else if (low == L"alt")                        mods |= MOD_ALT;
            else if (low == L"shift")                      mods |= MOD_SHIFT;
            else if (low == L"win" || low == L"super" || low == L"meta") mods |= MOD_WIN;
            else {
                UINT k = 0;
                if (KeyToVk(tok, k)) { vk = k; haveKey = true; }
            }
        }
        if (plus == std::wstring::npos) break;
        start = plus + 1;
    }
    return haveKey && vk != 0;
}

bool RegisterHotkeyFromString(HWND hwnd, int id, const std::wstring& spec) {
    UINT mods = 0, vk = 0;
    if (!ParseHotkey(spec, mods, vk)) return false;
    // MOD_NOREPEAT: one WM_HOTKEY per physical press, no autorepeat storm.
    return RegisterHotKey(hwnd, id, mods | MOD_NOREPEAT, vk) != 0;
}

} // namespace clipshot

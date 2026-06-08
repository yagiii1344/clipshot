#include "filename.h"

#include <windows.h>
#include <string>

namespace clipshot {
namespace {

struct PatternParts {
    bool hasToken = false;
    std::wstring prefix;
    std::wstring suffix;
    int padWidth = 0;
};

// Split "<prefix>{seq[:0N]}<suffix>" into its parts. If there is no {seq token,
// hasToken stays false and prefix holds the whole pattern.
PatternParts ParsePattern(const std::wstring& pattern) {
    PatternParts p;
    const size_t open = pattern.find(L"{seq");
    if (open == std::wstring::npos) { p.prefix = pattern; return p; }
    const size_t close = pattern.find(L'}', open);
    if (close == std::wstring::npos) { p.prefix = pattern; return p; }

    const std::wstring token = pattern.substr(open, close - open + 1); // {seq:04}
    const size_t colon = token.find(L':');
    if (colon != std::wstring::npos) {
        // Everything between ':' and the closing '}' — honor trailing digits as
        // the pad width (leading zero in "04" is conventional, not required).
        const std::wstring spec = token.substr(colon + 1, token.size() - colon - 2);
        int width = 0;
        for (wchar_t ch : spec) {
            if (ch >= L'0' && ch <= L'9') width = width * 10 + (ch - L'0');
        }
        p.padWidth = width;
    }
    p.hasToken = true;
    p.prefix = pattern.substr(0, open);
    p.suffix = pattern.substr(close + 1);
    return p;
}

} // namespace

std::wstring ExpandPattern(const std::wstring& pattern, int seq) {
    const PatternParts p = ParsePattern(pattern);
    if (!p.hasToken) return pattern;
    std::wstring num = std::to_wstring(seq);
    if (static_cast<int>(num.size()) < p.padWidth) {
        num.insert(num.begin(), p.padWidth - static_cast<int>(num.size()), L'0');
    }
    return p.prefix + num + p.suffix;
}

int NextSequence(const std::wstring& pattern,
                 const std::vector<std::wstring>& existing) {
    const PatternParts p = ParsePattern(pattern);
    if (!p.hasToken) return 1; // no running index in the pattern

    int maxSeq = 0;
    for (const std::wstring& name : existing) {
        if (name.size() < p.prefix.size() + p.suffix.size() + 1) continue;
        // Case-insensitive prefix/suffix match (Windows filenames).
        if (_wcsnicmp(name.c_str(), p.prefix.c_str(),
                      static_cast<unsigned>(p.prefix.size())) != 0) continue;
        if (!p.suffix.empty() &&
            _wcsnicmp(name.c_str() + name.size() - p.suffix.size(),
                      p.suffix.c_str(),
                      static_cast<unsigned>(p.suffix.size())) != 0) continue;

        const std::wstring mid =
            name.substr(p.prefix.size(),
                        name.size() - p.prefix.size() - p.suffix.size());
        if (mid.empty()) continue;

        long long val = 0;
        bool ok = true;
        for (wchar_t ch : mid) {
            if (ch < L'0' || ch > L'9') { ok = false; break; }
            val = val * 10 + (ch - L'0');
            if (val > 1000000000LL) { val = 1000000000LL; break; } // overflow guard
        }
        if (!ok) continue;
        if (static_cast<int>(val) > maxSeq) maxSeq = static_cast<int>(val);
    }
    return maxSeq + 1;
}

std::wstring NextFilePath(const std::wstring& folder, const std::wstring& pattern) {
    std::wstring base = folder;
    if (!base.empty() && base.back() != L'\\' && base.back() != L'/') base += L'\\';

    std::vector<std::wstring> names;
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((base + L"*").c_str(), &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
                names.push_back(fd.cFileName);
            }
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    }

    const int seq = NextSequence(pattern, names);
    return base + ExpandPattern(pattern, seq);
}

} // namespace clipshot

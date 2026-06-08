#include "paste.h"

#include <windows.h>
#include <cstring>

namespace clipshot {

bool SetClipboardText(const std::wstring& text) {
    if (!OpenClipboard(nullptr)) return false;
    bool ok = false;
    if (EmptyClipboard()) {
        const size_t bytes = (text.size() + 1) * sizeof(wchar_t);
        HGLOBAL h = GlobalAlloc(GMEM_MOVEABLE, bytes);
        if (h) {
            void* p = GlobalLock(h);
            if (p) {
                memcpy(p, text.c_str(), bytes);
                GlobalUnlock(h);
                // On success the clipboard takes ownership of h.
                if (SetClipboardData(CF_UNICODETEXT, h)) ok = true;
                else GlobalFree(h);
            } else {
                GlobalFree(h);
            }
        }
    }
    CloseClipboard();
    return ok;
}

void SendPaste() {
    INPUT in[4] = {};
    for (INPUT& i : in) i.type = INPUT_KEYBOARD;
    in[0].ki.wVk = VK_CONTROL;
    in[1].ki.wVk = 'V';
    in[2].ki.wVk = 'V';        in[2].ki.dwFlags = KEYEVENTF_KEYUP;
    in[3].ki.wVk = VK_CONTROL; in[3].ki.dwFlags = KEYEVENTF_KEYUP;
    SendInput(ARRAYSIZE(in), in, sizeof(INPUT));
}

void DeliverPath(const std::wstring& path, PasteMode mode) {
    SetClipboardText(path);
    if (mode == PasteMode::AutoPaste) {
        // Let the foreground app settle before the synthetic paste; without a
        // small gap some apps drop the very first injected keystroke.
        Sleep(40);
        SendPaste();
    }
}

} // namespace clipshot

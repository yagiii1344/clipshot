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
    // The capture is triggered from a Ctrl+Alt+V hotkey, so the user is usually
    // still physically holding Ctrl and Alt. A bare Ctrl+V injection is then read
    // by the target as Ctrl+Alt+V (the held Alt contaminates it) and does NOT
    // paste. So first force the modifier state clean by injecting key-ups for all
    // modifiers (Alt is the critical one), then inject a clean Ctrl+V. Extra
    // key-ups for not-actually-held keys are harmless.
    INPUT seq[12] = {};
    int n = 0;
    auto push = [&](WORD vk, DWORD flags) {
        seq[n].type = INPUT_KEYBOARD;
        seq[n].ki.wVk = vk;
        seq[n].ki.dwFlags = flags;
        ++n;
    };

    const WORD held[] = {
        VK_LMENU, VK_RMENU,       // Alt — the contaminating modifier
        VK_LWIN, VK_RWIN,
        VK_LSHIFT, VK_RSHIFT,
        VK_LCONTROL, VK_RCONTROL, // release Ctrl too, then re-assert it ourselves
    };
    for (WORD vk : held) push(vk, KEYEVENTF_KEYUP);

    push(VK_CONTROL, 0);
    push('V', 0);
    push('V', KEYEVENTF_KEYUP);
    push(VK_CONTROL, KEYEVENTF_KEYUP);

    SendInput(static_cast<UINT>(n), seq, sizeof(INPUT));
}

void DeliverPath(const std::wstring& path, PasteMode mode) {
    SetClipboardText(path);
    if (mode == PasteMode::AutoPaste) {
        // Let the foreground app settle (and the user begin releasing the
        // hotkey) before the synthetic paste. SendPaste also clears held
        // modifiers, so correctness does not depend on this delay.
        Sleep(60);
        SendPaste();
    }
}

} // namespace clipshot

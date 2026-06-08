#include "tray.h"

#include <shellapi.h>

namespace clipshot {

bool AddTrayIcon(HWND hwnd, UINT callbackMsg, UINT iconId, const wchar_t* tooltip) {
    NOTIFYICONDATAW nid = {};
    nid.cbSize = sizeof(nid);
    nid.hWnd = hwnd;
    nid.uID = iconId;
    nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    nid.uCallbackMessage = callbackMsg;
    nid.hIcon = LoadIcon(nullptr, IDI_APPLICATION); // own .ico is a deferred feature
    if (tooltip) wcsncpy_s(nid.szTip, tooltip, _TRUNCATE);
    return Shell_NotifyIconW(NIM_ADD, &nid) != FALSE;
}

void RemoveTrayIcon(HWND hwnd, UINT iconId) {
    NOTIFYICONDATAW nid = {};
    nid.cbSize = sizeof(nid);
    nid.hWnd = hwnd;
    nid.uID = iconId;
    Shell_NotifyIconW(NIM_DELETE, &nid);
}

UINT ShowTrayMenu(HWND hwnd) {
    HMENU menu = CreatePopupMenu();
    if (!menu) return 0;
    AppendMenuW(menu, MF_STRING, kCmdSettings, L"Open settings");
    AppendMenuW(menu, MF_STRING, kCmdFolder,   L"Open target folder");
    AppendMenuW(menu, MF_STRING, kCmdReload,   L"Reload settings");
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, kCmdExit,     L"Exit");

    POINT pt;
    GetCursorPos(&pt);
    // Classic Win32 requirement: foreground the owner so the menu dismisses on
    // an outside click.
    SetForegroundWindow(hwnd);
    const UINT cmd = TrackPopupMenu(
        menu, TPM_RIGHTBUTTON | TPM_RETURNCMD | TPM_NONOTIFY,
        pt.x, pt.y, 0, hwnd, nullptr);
    DestroyMenu(menu);
    return cmd;
}

} // namespace clipshot

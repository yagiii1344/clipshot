#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include <shellapi.h>
#include <shlobj.h>     // SHCreateDirectoryEx
#include <commctrl.h>   // InitCommonControlsEx
#include <string>

#include "config.h"
#include "tray.h"
#include "hotkey.h"
#include "clipboard_image.h"
#include "filename.h"
#include "paste.h"
#include "settings_dialog.h"

// Opt into Common Controls v6 so the settings dialog uses themed controls.
#pragma comment(linker, "/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

using namespace clipshot;

namespace {

constexpr UINT    kTrayCallback = WM_APP + 1;
constexpr UINT    kIconId       = 1;
constexpr int     kHotkeyId     = 1;
constexpr wchar_t kWindowClass[] = L"clipshotHiddenWindow";

Config g_config;
HINSTANCE g_hInst = nullptr;
UINT g_taskbarCreated = 0;  // shell broadcast id, set in wWinMain

void EnsureFolder(const std::wstring& folder) {
    // Creates intermediate directories; returns success if it already exists.
    SHCreateDirectoryExW(nullptr, folder.c_str(), nullptr);
}

void ShowBalloon(HWND hwnd, const wchar_t* title, const wchar_t* text) {
    NOTIFYICONDATAW nid = {};
    nid.cbSize = sizeof(nid);
    nid.hWnd = hwnd;
    nid.uID = kIconId;
    nid.uFlags = NIF_INFO;
    nid.dwInfoFlags = NIIF_INFO;
    wcsncpy_s(nid.szInfoTitle, title, _TRUNCATE);
    wcsncpy_s(nid.szInfo, text, _TRUNCATE);
    Shell_NotifyIconW(NIM_MODIFY, &nid);
}

// The core action: clipboard image -> PNG file -> path delivered.
void DoCapture(HWND hwnd) {
    if (!ClipboardHasImage()) {
        ShowBalloon(hwnd, L"clipshot", L"No image on the clipboard.");
        return;
    }
    EnsureFolder(g_config.targetFolder);
    const std::wstring path =
        NextFilePath(g_config.targetFolder, g_config.filenamePattern);
    if (!SaveClipboardImageAsPng(path)) {
        ShowBalloon(hwnd, L"clipshot", L"Could not save the clipboard image.");
        return;
    }
    DeliverPath(path, g_config.pasteMode);
    if (g_config.pasteMode == PasteMode::ClipboardOnly) {
        ShowBalloon(hwnd, L"clipshot", L"Saved. Path copied to clipboard.");
    }
}

void ReloadConfig(HWND hwnd) {
    g_config = LoadConfig();
    UnregisterHotKey(hwnd, kHotkeyId);
    if (!RegisterHotkeyFromString(hwnd, kHotkeyId, g_config.hotkey)) {
        ShowBalloon(hwnd, L"clipshot",
                    L"Invalid hotkey in settings; binding cleared.");
    }
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    // The shell broadcasts "TaskbarCreated" when the taskbar (re)appears — at
    // login before Explorer is ready, or after an Explorer restart. Re-add the
    // tray icon so it never silently goes missing.
    if (g_taskbarCreated != 0 && msg == g_taskbarCreated) {
        AddTrayIcon(hwnd, kTrayCallback, kIconId, L"clipshot");
        return 0;
    }

    switch (msg) {
    case WM_HOTKEY:
        if (static_cast<int>(wParam) == kHotkeyId) DoCapture(hwnd);
        return 0;

    case kTrayCallback:
        if (LOWORD(lParam) == WM_RBUTTONUP || LOWORD(lParam) == WM_LBUTTONUP ||
            LOWORD(lParam) == WM_CONTEXTMENU) {
            switch (ShowTrayMenu(hwnd)) {
            case kCmdSettings:
                // Open the settings dialog; on Save, reload config + re-register.
                if (ShowSettingsDialog(hwnd, g_hInst)) {
                    ReloadConfig(hwnd);
                }
                break;
            case kCmdFolder:
                EnsureFolder(g_config.targetFolder);
                ShellExecuteW(hwnd, L"open", g_config.targetFolder.c_str(),
                              nullptr, nullptr, SW_SHOWNORMAL);
                break;
            case kCmdAbout:
                MessageBoxW(hwnd,
                    L"clipshot\n\n"
                    L"Nearly-invisible tray tool: clipboard image -> PNG file -> path.\n\n"
                    L"Version 0.1.0\n"
                    L"Copyright (C) 2026 Rolf Fleckenstein",
                    L"About clipshot", MB_OK | MB_ICONINFORMATION);
                break;
            case kCmdExit:
                DestroyWindow(hwnd);
                break;
            default:
                break;
            }
        }
        return 0;

    case WM_DESTROY:
        RemoveTrayIcon(hwnd, kIconId);
        UnregisterHotKey(hwnd, kHotkeyId);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

} // namespace

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int) {
    // Single instance: a second launch exits quietly.
    HANDLE mutex = CreateMutexW(nullptr, TRUE, L"clipshotSingleInstanceMutex");
    if (mutex && GetLastError() == ERROR_ALREADY_EXISTS) {
        CloseHandle(mutex);
        return 0;
    }

    g_hInst = hInstance;
    // Apartment-threaded COM is needed by the folder picker (BIF_NEWDIALOGSTYLE).
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    INITCOMMONCONTROLSEX icc = { sizeof(icc), ICC_STANDARD_CLASSES | ICC_WIN95_CLASSES };
    InitCommonControlsEx(&icc);

    Gdiplus::GdiplusStartupInput gdiplusStartupInput;
    ULONG_PTR gdiplusToken = 0;
    Gdiplus::GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, nullptr);

    g_config = LoadConfig();

    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = kWindowClass;
    RegisterClassExW(&wc);
    g_taskbarCreated = RegisterWindowMessageW(L"TaskbarCreated");

    // A normal top-level window that is simply never shown: it can become
    // foreground (needed for the tray menu) and reliably receives WM_HOTKEY and
    // the tray callback. See ARCHITECTURE.md.
    HWND hwnd = CreateWindowExW(0, kWindowClass, L"clipshot", WS_OVERLAPPED,
                                0, 0, 0, 0, nullptr, nullptr, hInstance, nullptr);
    if (!hwnd) {
        Gdiplus::GdiplusShutdown(gdiplusToken);
        if (mutex) CloseHandle(mutex);
        return 1;
    }

    AddTrayIcon(hwnd, kTrayCallback, kIconId, L"clipshot");
    if (!RegisterHotkeyFromString(hwnd, kHotkeyId, g_config.hotkey)) {
        ShowBalloon(hwnd, L"clipshot", L"Could not register the configured hotkey.");
    }

    MSG m;
    while (GetMessageW(&m, nullptr, 0, 0) > 0) {
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }

    Gdiplus::GdiplusShutdown(gdiplusToken);
    CoUninitialize();
    if (mutex) CloseHandle(mutex);
    return 0;
}

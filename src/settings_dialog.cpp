#include "settings_dialog.h"
#include "resource.h"
#include "config.h"
#include "hotkey.h"
#include "autostart.h"

#include <windows.h>
#include <shlobj.h>   // SHBrowseForFolder
#include <string>

namespace clipshot {
namespace {

std::wstring GetText(HWND dlg, int id) {
    HWND h = GetDlgItem(dlg, id);
    const int len = GetWindowTextLengthW(h);
    if (len <= 0) return L"";
    std::wstring s(static_cast<size_t>(len) + 1, L'\0');
    const int got = GetWindowTextW(h, &s[0], len + 1);
    s.resize(static_cast<size_t>(got));
    return s;
}

void SetText(HWND dlg, int id, const std::wstring& s) {
    SetWindowTextW(GetDlgItem(dlg, id), s.c_str());
}

// Classic shell folder picker. BIF_NEWDIALOGSTYLE needs COM on the thread; the
// app initializes COM (apartment-threaded) at startup.
std::wstring BrowseForFolder(HWND owner, const std::wstring& /*initial*/) {
    BROWSEINFOW bi = {};
    bi.hwndOwner = owner;
    bi.lpszTitle = L"Choose the folder where screenshots are saved";
    bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_EDITBOX | BIF_NEWDIALOGSTYLE;

    LPITEMIDLIST pidl = SHBrowseForFolderW(&bi);
    if (!pidl) return L"";

    wchar_t path[MAX_PATH];
    std::wstring result;
    if (SHGetPathFromIDListW(pidl, path)) result = path;
    CoTaskMemFree(pidl);
    return result;
}

INT_PTR CALLBACK DlgProc(HWND dlg, UINT msg, WPARAM wParam, LPARAM /*lParam*/) {
    switch (msg) {
    case WM_INITDIALOG: {
        const Config c = LoadConfig();
        SetText(dlg, IDC_HOTKEY, c.hotkey);
        SetText(dlg, IDC_FOLDER, c.targetFolder);
        SetText(dlg, IDC_PATTERN, c.filenamePattern);

        HWND combo = GetDlgItem(dlg, IDC_PASTEMODE);
        SendMessageW(combo, CB_ADDSTRING, 0,
                     reinterpret_cast<LPARAM>(L"Auto-paste path into focused window"));
        SendMessageW(combo, CB_ADDSTRING, 0,
                     reinterpret_cast<LPARAM>(L"Copy path to clipboard only"));
        SendMessageW(combo, CB_SETCURSEL,
                     c.pasteMode == PasteMode::ClipboardOnly ? 1 : 0, 0);

        CheckDlgButton(dlg, IDC_AUTOSTART,
                       IsAutostartEnabled() ? BST_CHECKED : BST_UNCHECKED);

        // Owner window is hidden, so make sure the dialog comes to the front.
        SetForegroundWindow(dlg);
        return TRUE;
    }

    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDC_BROWSE: {
            const std::wstring picked = BrowseForFolder(dlg, GetText(dlg, IDC_FOLDER));
            if (!picked.empty()) SetText(dlg, IDC_FOLDER, picked);
            return TRUE;
        }
        case IDOK: {
            Config c;
            c.hotkey = GetText(dlg, IDC_HOTKEY);
            c.targetFolder = GetText(dlg, IDC_FOLDER);
            c.filenamePattern = GetText(dlg, IDC_PATTERN);
            const LRESULT sel =
                SendMessageW(GetDlgItem(dlg, IDC_PASTEMODE), CB_GETCURSEL, 0, 0);
            c.pasteMode = (sel == 1) ? PasteMode::ClipboardOnly : PasteMode::AutoPaste;

            UINT mods = 0, vk = 0;
            if (!ParseHotkey(c.hotkey, mods, vk)) {
                MessageBoxW(dlg,
                            L"That hotkey could not be understood.\n"
                            L"Use modifiers + a key, for example: Ctrl+Alt+V",
                            L"clipshot", MB_OK | MB_ICONWARNING);
                return TRUE; // keep the dialog open
            }
            if (c.targetFolder.empty()) {
                MessageBoxW(dlg, L"Please choose a target folder.",
                            L"clipshot", MB_OK | MB_ICONWARNING);
                return TRUE;
            }
            if (c.filenamePattern.empty()) c.filenamePattern = L"screenshot_{seq:04}.png";

            SaveConfig(c);
            SetAutostart(IsDlgButtonChecked(dlg, IDC_AUTOSTART) == BST_CHECKED);
            EndDialog(dlg, IDOK);
            return TRUE;
        }
        case IDCANCEL:
            EndDialog(dlg, IDCANCEL);
            return TRUE;
        }
        return FALSE;
    }
    return FALSE;
}

} // namespace

bool ShowSettingsDialog(HWND owner, HINSTANCE hInst) {
    const INT_PTR r =
        DialogBoxParamW(hInst, MAKEINTRESOURCEW(IDD_SETTINGS), owner, DlgProc, 0);
    return r == IDOK;
}

} // namespace clipshot

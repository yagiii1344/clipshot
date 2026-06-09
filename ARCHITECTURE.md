# clipshot — Architecture

Load-bearing structural cut for the Win32 implementation. Kept here (not in
`PROJECT_SPEC.md`) because the threading invariant and module seams are what
make the rest correct.

## Process shape

A single-threaded GUI program. `wWinMain` creates one hidden top-level window
(never shown) that owns:

- the tray icon (`Shell_NotifyIcon`), receiving callbacks via a custom
  `WM_APP`-based message, and
- the global hotkey (`RegisterHotKey`), delivered as `WM_HOTKEY`.

The window's message loop is the single event hub. There are no worker threads.

## Load-bearing invariant

Clipboard access (`OpenClipboard`/`GetClipboardData`), setting clipboard text,
and `SendInput` all run on the GUI thread inside the window procedure. This is
required: `SendInput` and clipboard ownership behave correctly only on a thread
with a message queue, and the foreground window at the moment `WM_HOTKEY`
arrives is the user's target window. Do not move capture/paste onto a background
thread without revisiting this.

## Modules (`src/`)

| Module | Responsibility | Win32 / libs |
|--------|----------------|--------------|
| `main.cpp` | `wWinMain`, window class, message loop, GDI+/COM/common-controls init, hotkey → capture → deliver wiring, tray menu handling (incl. opening the settings dialog), re-adds the tray icon on `TaskbarCreated` | user32 |
| `config.{h,cpp}` | INI load/save, defaults, `%APPDATA%` path, env-var expansion | shell32, ole32 |
| `hotkey.{h,cpp}` | Parse `"Ctrl+Alt+V"` → modifiers + VK; register/unregister | user32 |
| `clipboard_image.{h,cpp}` | Detect image on clipboard; produce a PNG file (PNG format direct, else DIB→GDI+) | gdiplus |
| `png_writer.{h,cpp}` | GDI+ PNG encoder lookup + `Bitmap::Save` | gdiplus |
| `filename.{h,cpp}` | **Pure:** pattern expansion + next-sequence from a name list. **Impure:** scan folder → next path | kernel32 (scan only) |
| `paste.{h,cpp}` | Set clipboard text; send `Ctrl+V`; deliver-by-mode | user32 |
| `tray.{h,cpp}` | Tray icon add/remove; build + track the context menu | shell32, user32 |
| `autostart.{h,cpp}` | Install a stable exe copy to `%LOCALAPPDATA%\clipshot`; enable/disable run-at-login via the HKCU `...\Run` value | advapi32, shell32 |
| `settings_dialog.{h,cpp}` | Modal settings dialog: load/save config, folder picker, autostart toggle | user32, comctl32, shell32 |
| `settings.rc` / `resource.h` | Dialog template + control IDs | (resource) |

## Seam that enables testing

`filename.{h,cpp}` separates the pure functions `ExpandPattern` and
`NextSequence(pattern, existingNames)` from the filesystem scan
(`NextFilePath`). The unit tests exercise the pure pair without touching disk;
the scan is thin glue on top.

## Control flow on hotkey

```
WM_HOTKEY
  → ClipboardHasImage()?            (clipboard_image)
      no  → tray balloon "no image", stop
      yes → EnsureFolder(targetFolder)            (config/main)
            path = NextFilePath(folder, pattern)  (filename)
            SaveClipboardImageAsPng(path)         (clipboard_image → png_writer)
            DeliverPath(path, pasteMode)          (paste)
```

## Build / link

`add_executable(clipshot WIN32 … src/settings.rc)` → `/SUBSYSTEM:WINDOWS` (no
console). Linked: `gdiplus shell32 user32 gdi32 ole32 comctl32 advapi32`. Unicode
build (`UNICODE`/`_UNICODE`); a linker manifest pragma opts into Common Controls
v6 so the settings dialog is themed. Test target `clipshot_tests` is a console
executable over `filename.cpp` + `tests/test_filename.cpp`.

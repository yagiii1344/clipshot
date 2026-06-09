# clipshot — Project Spec

Primary startup specification. Bounded to the first slice.

## Purpose

Automate the screenshot → CLI workflow on Windows 11. CLIs such as Claude Code
and Codex cannot accept a pasted image; they accept a file path. `clipshot`
turns a clipboard image into a saved PNG and hands back its path with one
keypress.

## In scope (first slice)

- Invisible tray program (no main window, `/SUBSYSTEM:WINDOWS`).
- One global, configurable hotkey (`RegisterHotKey`).
- Read image from clipboard (registered `PNG` format, else `CF_DIBV5`/`CF_DIB`).
- Encode/save as PNG (GDI+) into a configurable folder.
- Running filename from a configurable pattern (`{seq}` / `{seq:0N}`).
- Deliver the saved path: clipboard text + optional simulated `Ctrl+V`
  (`SendInput`) into the focused window. Mode switchable in settings.
- Settings via a small Win32 dialog (tray -> Settings...), persisted as an INI;
  the dialog also toggles autostart at login.

## Out of scope / non-goals (now)

- No OCR, no image editing/annotation, no thumbnails/history/gallery.
- No cloud upload or sharing.
- No installer or code-signing.
- No multi-monitor or DPI special-casing beyond what GDI+ gives for free.

## Behaviour details

- **Hotkey fires:** if no image on clipboard → tray balloon "no image",
  nothing written. If image present → save, then deliver path.
- **Filename:** next index = (highest existing index matching the pattern in
  the target folder) + 1; starts at 1 when folder is empty.
- **Target folder:** created if missing; env vars in the path are expanded.
- **Delivering path overwrites the clipboard** with the path text (the image is
  already saved). This is intentional.
- **Auto-paste** sends `Ctrl+V` to whatever window had focus when the hotkey
  fired (the tray app has no visible window of its own). Because the hotkey
  itself holds Ctrl+Alt down, auto-paste first injects key-ups for the held
  modifiers (Alt would otherwise turn the synthetic `Ctrl+V` into `Ctrl+Alt+V`
  and nothing would paste), then injects a clean `Ctrl+V`.
- **Settings dialog:** the tray "Settings..." item opens a small Win32 dialog
  (hotkey, target folder + browse, filename pattern, on-capture mode, autostart).
  Saving writes the INI, applies the autostart setting, and the app reloads and
  re-registers the hotkey live.
- **Autostart:** enabling installs a stable copy of the exe to
  `%LOCALAPPDATA%\clipshot\clipshot.exe` and registers that under the per-user
  `...\CurrentVersion\Run` key (so autostart survives cleaning or rebuilding the
  `build/` folder); disabling deletes the Run value. The registry is the source
  of truth for this, not the INI.
- **Tray icon resilience:** clipshot re-adds its tray icon on the shell's
  `TaskbarCreated` broadcast, so the icon still appears when it launches before
  Explorer at login, or after an Explorer restart.
- **About:** the tray menu's "About clipshot..." item shows a small box with the
  name, version, and copyright.

## Load-bearing decisions

- **Toolchain:** CMake + MSVC (Visual Studio Community 2026 detected). Build is
  driven by `scripts\build.ps1`, which finds VS via `vswhere` so no Developer
  Prompt / PATH setup is needed. This is also the local verify standard.
- **Dependency-arm:** pure Win32 + GDI+. No package manager, no vcpkg.
- **Config format = INI, not JSON.** Deliberate deviation from the initial
  plan: `WritePrivateProfileString`/`GetPrivateProfileString` are native and
  zero-dependency, and INI is friendlier to hand-edit than JSON. Recorded in the
  Phase B exit report.
- **PNG-first clipboard read:** prefer the registered `PNG` clipboard format
  (lossless, what modern capture tools provide); fall back to DIB via GDI+.

## Minimal success criterion (first slice)

Press the hotkey with a screenshot on the clipboard → a PNG appears in the
target folder with a running name → its path is pasted into / available for the
focused window. Settings (hotkey, folder, pattern, paste mode) are read from the
INI and a Reload applies changes without restarting.

## Verification

See `.dev-factory/quality.contract.json`.
- `fast`: `scripts\build.ps1` configures and builds Release without errors;
  `clipshot.exe` is produced.
- `full`: additionally builds and runs the unit tests (`scripts\build.ps1 -Tests`),
  which cover the pure filename logic (pattern expansion + next-sequence).
- Manual: the end-to-end hotkey behaviour above (a tray app is not meaningfully
  verifiable headless).

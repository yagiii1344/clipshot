# DEFERRED_FEATURES.md
Role: companion surface for consciously deferred later features or capabilities
Last updated: 2026-06-07

Consciously deferred during Phase B clarification. Not a roadmap or backlog dump —
only items deliberately kept out of the first slice.

- **Graphical settings dialog** (folder picker + interactive hotkey capture). The
  first slice uses the INI file + tray menu instead.
- **Custom tray icon** (`.ico`). The first slice uses the stock `IDI_APPLICATION`.
- **OCR / text extraction** from the captured image.
- **Image editing / annotation** before saving.
- **Capture history / gallery** and re-copy of earlier captures.
- **Cloud upload or sharing** of the saved file.
- **Auto-start on login** (registry Run key or Startup-folder registration).
- **Installer and code-signing.**
- **CF_BITMAP-only sources and DIB alpha edge-cases.** The first slice prefers the
  registered `PNG` clipboard format, then falls back to `CF_DIBV5`/`CF_DIB`.
- **Automated tests for the Win32-bound modules** (clipboard/tray/hotkey/paste).
  Currently verified manually.

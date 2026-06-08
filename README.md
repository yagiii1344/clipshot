# clipshot

> Stage: 🔨 forge

Nearly-invisible Windows 11 tray utility. One configurable hotkey grabs the
image currently on the clipboard, writes it as a PNG into a configurable
folder with a running filename, and delivers the saved file path into the
focused window — so pasting a screenshot into a CLI (Claude Code, Codex, …)
becomes a single keypress instead of a click marathon.

## What it does

1. Press the global hotkey (default `Ctrl+Alt+V`, configurable).
2. If the clipboard holds an image, it is saved as PNG into the target folder
   (default `%USERPROFILE%\Pictures\clipshot`) using the filename pattern
   (default `screenshot_{seq:04}.png`, running index).
3. The absolute file path is delivered:
   - **auto-paste** (default): path goes on the clipboard and `Ctrl+V` is sent
     to the focused window, or
   - **clipboard-only**: path goes on the clipboard, you paste yourself.

All of this is controlled from the tray icon.

## Startup surfaces (roles)

| File | Role |
|------|------|
| `README.md` | Human entry point — what this is, how to build/run |
| `PROJECT_SPEC.md` | Bounded scope, behaviour, constraints, decisions |
| `ARCHITECTURE.md` | Win32 layering and load-bearing invariants |
| `AGENTS.md` | Agent rules + code-comment policy for this project |
| `CLAUDE.md` | Short Claude-specific companion (mirrors `AGENTS.md`) |
| `brain/DEFERRED_FEATURES.md` | Consciously deferred later features |
| `.dev-factory/quality.contract.json` | Machine-readable verify profiles |

## Build

The build is PATH-independent — it locates Visual Studio (MSVC + bundled
CMake) via `vswhere`:

```powershell
scripts\build.ps1            # configure + Release build
scripts\build.ps1 -Tests     # also build + run the unit tests
```

Output: `build\Release\clipshot.exe` (no console window — `/SUBSYSTEM:WINDOWS`).

## Configuration

Configure everything from the tray menu → **Settings…** (a small dialog: hotkey,
target folder + browse, filename pattern, on-capture mode, and a **Start with
Windows** checkbox). Settings are stored in `%APPDATA%\clipshot\clipshot.ini`
(created on first run); you can still hand-edit it if you prefer. Keys:

| Key | Default | Meaning |
|-----|---------|---------|
| `hotkey` | `Ctrl+Alt+V` | Global capture hotkey |
| `targetFolder` | `%USERPROFILE%\Pictures\clipshot` | Where PNGs are written (env vars allowed) |
| `filenamePattern` | `screenshot_{seq:04}.png` | `{seq}` / `{seq:0N}` running index |
| `pasteMode` | `autopaste` | `autopaste` or `clipboard` |

## Status

Forge stage, first slice. See `PROJECT_SPEC.md` for what is in and out of scope.

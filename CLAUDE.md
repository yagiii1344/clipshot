# clipshot — Claude Code companion

Concise Claude-specific surface. The authority for shared standards is
`AGENTS.md`; read it plus `PROJECT_SPEC.md` and `ARCHITECTURE.md` first.

## Quick facts

- Native Win32 + GDI+, C++17, CMake + MSVC. Tray-only, no main window.
- Dependency-arm: no package manager, no vcpkg, no vendored mega-headers.
- Config is an INI at `%APPDATA%\clipshot\clipshot.ini`.

## Build / verify

```powershell
scripts\build.ps1            # configure + Release build (= fast verify)
scripts\build.ps1 -Tests     # also build + run unit tests (= full verify)
```

`scripts\build.ps1` finds Visual Studio via `vswhere` — no Developer Prompt or
PATH setup needed.

## Must-hold invariant

Clipboard access, `SetClipboardData`, and `SendInput` stay on the GUI thread in
the window procedure (see `ARCHITECTURE.md`). Don't background them silently.

## When changing filename logic

`ExpandPattern` / `NextSequence` are pure and unit-tested — update
`tests/test_filename.cpp` in the same change.

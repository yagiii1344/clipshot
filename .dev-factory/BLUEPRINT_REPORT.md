# Phase B Exit Report - clipshot
Date: 2026-06-07
Entry path: dev-blueprint clipshot -Finalize -Init generic

## 1. Slice type
**Greenfield.** No Phase A material existed (only the `dev-stage`-created `.stage`
and a placeholder README); the project was built from a clear, well-specified idea.

## 2. Read of starting state
The Phase A folder held only `.stage` (seed) and a one-line placeholder README.
Nothing to adopt or integrate, so the kernel and all source were authored fresh.

## 3. Kernel files created or adopted
- README.md          - written by agent (human entry: what it is, build, config)
- AGENTS.md          - written by agent (agent rules + code-comment policy)
- PROJECT_SPEC.md    - written by agent (scope, behaviour, load-bearing decisions)
- .stage             - advanced to forge
- CLAUDE.md          - created (concise Claude companion mirroring AGENTS.md)

## 4. Framework / stack files created or adopted
- CMakeLists.txt           - app target (WIN32, /SUBSYSTEM:WINDOWS) + test target
- scripts/build.ps1        - vswhere -> CMake configure+build; the verify standard
- .gitignore               - build output, CMake, VS, binaries
- src/ (8 modules)         - main, config, hotkey, clipboard_image, png_writer,
                             filename, paste, tray (+ headers)
- tests/test_filename.cpp  - dependency-free unit harness (pure filename logic)
- release-please-config.json, .release-please-manifest.json,
  .github/workflows/release-please.yml - by installer (release-type: generic)

## 5. Project-specific spec files created or initialized
- ARCHITECTURE.md - created (canonical name). Load-bearing: Win32 module layering
  and the GUI-thread invariant for clipboard / SendInput.
- DATA_MODEL.md / API_SPEC.md / UI_SCOPE.md / DECISIONS.md - not created (not
  load-bearing). Early decisions are folded into PROJECT_SPEC.md "Load-bearing
  decisions".

## 6. Verification surfaces (installer result + agent fill)
- git: initialized
- github: created:private (pushed)
- docs_sync_hook: installed
- verify_hook: installed
- quality_contract: filled by agent - profiles.fast = scripts/build.ps1,
  profiles.full = scripts/build.ps1 -Tests; one honest gap declared (Win32
  modules verified manually)
- release_please: installed:generic
- projects_overview: added
- Build verified GREEN before finalize: Release build + unit tests (1/1) passed.

Deferred guardrail tasks:
- **Workspace pre-commit hook generation bug** (not clipshot-specific): the
  installed `.git/hooks/pre-commit` had missing newlines (`fi` glued to the next
  command), causing `line 11: syntax error: unexpected end of file`. The local
  clipshot hook was repaired by hand; the root cause in the workspace installer
  is flagged as a separate task.

## 7. Workspace principles inherited
- Inherit-first (always): Workspace Legibility, Single Source of Truth, Guardrails
  over Implicit Interpretation, Explicit Role Marking - confirmed embodied via the
  kernel files, the role table in README, and the guardrails.
- Inherit-later adopted now:
  - Human vs Agent Surfaces - README is the human surface; AGENTS.md + CLAUDE.md
    are the agent surfaces.
  - Reality vs Meaning Separation - ARCHITECTURE.md (structure/invariants) is kept
    distinct from PROJECT_SPEC.md (meaning/scope).
  - Slice-Based Structural Evolution - explicit first slice + DEFERRED_FEATURES.md.
  - Reality-Sync over Narrative Comfort - docs describe the built reality (e.g. the
    config is INI, not the originally-planned JSON; the "console" is really the
    focused window).
- Inherit-later deferred: none.

## 8. Tensions, residual uncertainty, deliberate narrow boundaries
- **Config format = INI, not JSON.** Deliberate deviation from the initial plan:
  native `WritePrivateProfileString` is zero-dependency and INI is friendlier to
  hand-edit. Documented in PROJECT_SPEC.md.
- **"Insert into the console" = focused window only.** A tray app cannot target a
  specific console; it acts on the foreground window via clipboard + SendInput.
  Surfaced, not glossed.
- **Win32-bound modules are not auto-tested.** Only the pure filename logic is unit
  tested; clipboard/tray/hotkey/paste are verified manually. Named as a gap in the
  quality contract.
- **Workspace hook generator bug** (see section 6) - external to this project.

## 9. Deferred items (-> brain/DEFERRED_FEATURES.md)
Graphical settings dialog; custom .ico; OCR; image editing; capture history; cloud
upload; auto-start on login; installer/code-signing; CF_BITMAP-only + DIB alpha
edge cases; automated tests for Win32-bound modules.

## 10. Entry path used
dev-blueprint clipshot -Finalize -Init generic -Description "Win11 tray tool: clipboard image to PNG file, path delivered to focused window"
Reason: a clear greenfield with no Phase A material, but C++ needs the `generic`
release-type which `dev-new -Init` does not offer; the blueprint path let the agent
author real kernel content and run the full guardrail install in one pass.

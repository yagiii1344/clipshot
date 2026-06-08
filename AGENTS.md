# clipshot — Agent Rules

Project-local agent policy. Shared standards live here; `CLAUDE.md` mirrors the
essentials for Claude Code.

## Orientation

- Read `PROJECT_SPEC.md` (scope/behaviour/decisions) and `ARCHITECTURE.md`
  (modules + the GUI-thread invariant) before changing code.
- This is a native Win32 + GDI+ C++17 program. Stay dependency-arm: no package
  manager, no vcpkg, no vendored mega-headers. Prefer native Win32 APIs.

## Build & verify

- Build/verify via `scripts\build.ps1` (locates VS via `vswhere`; no Developer
  Prompt needed). `-Tests` also builds and runs the unit tests.
- The verify contract is `.dev-factory/quality.contract.json`
  (`fast` = build, `full` = build + tests). Do not invent other commands.
- When you change the pure filename logic (`ExpandPattern` / `NextSequence`),
  add or update a case in `tests/test_filename.cpp` in the same change.

## Load-bearing invariant (do not break silently)

Clipboard, `SetClipboardData`, and `SendInput` run on the GUI thread inside the
window procedure. Moving capture/paste to a background thread changes foreground
and clipboard-ownership semantics — see `ARCHITECTURE.md` before attempting it.

## Code-comment policy

- Comment intent, invariants, edge cases, workarounds, and security/perf or
  cross-file assumptions — not what the code already plainly says.
- Win32 has many non-obvious contracts (DIB bit layout, clipboard ownership,
  `SendInput` timing, GDI+ encoder lookup). Where behaviour depends on such a
  contract, say so in one line.
- Public/reusable functions get a brief docstring when inputs, outputs, or
  caveats would otherwise be unclear.
- Keep touched comments true to the code; fix or delete stale ones.

## Docs belong to the change

Update `README.md`, `PROJECT_SPEC.md`, and/or `ARCHITECTURE.md` in the same
commit as the behaviour change. The docs-sync hook will block drift.

## Conventional Commits

Commits follow `<type>(<scope>): <subject>`
(`feat`, `fix`, `docs`, `refactor`, `chore`, …); enforced by `dev-commit`.

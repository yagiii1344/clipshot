# Regression Log

This log tracks recurring bugs and fragile invariants.

It is not:

- a feature backlog (see `brain/DEFERRED_FEATURES.md`)
- an ADR log (see `brain/decisions.md` / `DECISIONS.md`)
- a general bug tracker

Use it for bugs that returned, or fixes that rely on fragile invariants future agents could
easily break (threading, hooks, focus, lifecycle, event/async ordering, hydration /
client-server boundaries, caching, persisted state, schema migration, file-path /
workspace-root assumptions, listener cleanup, init/cleanup order, debounce/throttle).

## How to use

Before non-trivial bugfixes:

1. Check this log.
2. Check relevant git history (`git log` / `git blame`) when the bug is recurring,
   fragile, lifecycle/order-related, or historically suspicious.
3. If a related entry exists, update it instead of creating a parallel fix.
4. Make the guard explicit in code, tests, templates, process docs, or architecture docs.
5. Pin a `// See brain/REGRESSION_LOG.md ("REG-YYYY-MM-DD-short-title")` comment at the
   code site that enforces the invariant when the guard is local code.

Full workspace rule: `C:\dev\brain\AGENTS.md` -> "Regression Discipline".

## Entries

<!--

## REG-YYYY-MM-DD-short-title

- Symptom:
- Cause:
- Invariant / Guard:
- Enforced at:
- History:
- Watch out for:

-->

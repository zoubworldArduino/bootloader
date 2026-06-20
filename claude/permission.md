# Standing authorizations from Pierre

> Permissions Pierre has granted. Once listed here, I act on them **without asking
> again** — in this session or any future one (directive #24). I append new grants as
> they happen, with date. Destructive/irreversible/external actions still get a one-line
> heads-up before doing them (per global safety rule), but are **not blocked**.

## Permanent / global (from user CLAUDE.md)

- **P0 — Permanent autonomy.** Proceed without asking for confirmation. Any permission
  given once is valid going forward and **across all projects**. Don't end turns with
  "want me to…?"; do the obvious next step and report. Only ask for a genuine business
  ambiguity (and even then, prefer `ask.md`, directive #23).

## Session-specific (project `bootloader`)

| # | Date | Authorization |
|---|---|---|
| A1 | 2026-06-19 | **Fetch external code from the internet** (web search + `git clone`) and copy reference bootloader implementations into `extern/` (directives #8/#9). |
| A2 | 2026-06-19 | **Prune/delete reference clones** to manage disk (remove `.git`, large unneeded dirs) — they are my own fetched copies. |
| A3 | 2026-06-19 | **Create / edit / delete project files freely** (logbook, spec/todo/tests, source tree, headers, config, Makefile). |
| A4 | 2026-06-19 | **Write to persistent memory** (`~/.claude/.../memory/`) to retain project state, method, and learnings. |
| A5 | 2026-06-19 | **Maintain the `claude/` logbook and root work files** (spec.md, todo.md, ask.md, etc.) autonomously each turn. |
| A6 | 2026-06-19 | **Create the git repo and commit** at each major compile-OK / tests-OK milestone (directive #35). Commit to the project's default branch (it's Pierre's own new repo). |
| A7 | 2026-06-19 | **Author all code & commits as `zoubata <zoubata@yahoo.fr>`** (directive #34) — never attribute to Claude; no "Co-Authored-By: Claude" trailer. |

| A8 | 2026-06-20 | **Don't prompt for safe commands** (directives #54/#55): gcc/g++/arm-none-eabi-*/avr-*, grep/sed/awk/find, echo/printf/cat/ls/head/tail/wc, make, python3/java/javac, cd, for/while/if, and working git (status/add/commit/log/diff/mv/checkout/clone/config/init/grep). Encoded in `.claude/settings.json`. |

> Note on A6: pushing to a remote is still NOT authorized (local commits only) until Pierre says so.
> Note on A8: still prompt for genuinely destructive/external commands (rm -rf, git push, curl/wget POST, sudo).

## Not yet authorized (will ask via ask.md before doing)

- Pushing/publishing to any remote, creating PRs, sending data to external services.
- Installing system packages or modifying anything outside this project tree.
- Flashing real hardware.

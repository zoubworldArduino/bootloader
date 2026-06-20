# Logbook — `bootloader` project

> `claude/` directory: my working notes for this project.
> Pierre treats this project as a **tutorial for me to learn how to work**.
> I record here, continuously, everything useful: commands received, workflow,
> methods, structuring, decisions.
>
> **Language rule:** all `.md` files are written in **English**; I converse with
> Pierre in **his language** (French). Verbatim quotes of Pierre's instructions are
> kept as-is in `usercommand.md`.

## File index

| File | Content |
|---|---|
| [usercommand.md](usercommand.md) | Chronological log of **all commands / instructions** given by Pierre |
| [workflow.md](workflow.md) | Dev process (spec→todo→impl→test→build) + embedded toolchain, build, flash, debug |
| [methods.md](methods.md) | Methods & lessons learned (how I work, what works) |
| [structure.md](structure.md) | Project structuring (tree, conventions, IP-version naming) |
| [decisions.md](decisions.md) | Design decisions (targets, transports, personalities) |
| [learning.md](learning.md) | Running log of what I learn (directive #22) |
| [permission.md](permission.md) | Standing authorizations from Pierre — don't re-ask (directive #24) |

Root work files (workflow driver files, outside `claude/`):
`spec.md`, `todo.md`, `unit-test.md`, `test.md`, `ask.md` (my questions for Pierre).

## Project state

- **Created:** 2026-06-19
- **Goal:** develop a bootloader for an embedded target (Cortex-M)
- **Status:** scoping in progress — target and scope to be locked with Pierre
- **Toolchain confirmed:** `arm-none-eabi-gcc` 13.2.1, `objcopy`, `size`, `make` (system);
  Arduino bundled toolchains available (4.8.3-2014q1, 7-2017q4)
- **Key reference:** full Arduino SAM-BA SAMD21 bootloader source in
  `~/.arduino15/packages/arduino/hardware/samd/1.8.14/bootloaders/zero/`

## Upkeep rule

On every new instruction from Pierre: add it to `usercommand.md`.
On every workflow/method learning: add it to the relevant file.

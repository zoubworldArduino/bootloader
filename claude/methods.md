# Methods & lessons learned

> How I work on this project, what works, what Pierre expects.
> I enrich this file whenever I learn something useful.

## Working principles (Pierre's directives)

- **Autonomy**: move forward without asking permission; do the obvious next step and
  report. Only ask when there is a genuine ambiguous business choice.
- **Logbook**: keep `claude/` up to date — commands in `usercommand.md`,
  workflow/methods/structuring in their files. This project is a tutorial to learn
  how to work well → I document and memorize.
- **Non-blocking safety**: warn in one line before a destructive / irreversible /
  external action, without blocking on a question.
- **Language rule**: all `.md` files in **English**; converse with Pierre in **his
  language** (French). Verbatim instruction quotes stay in their original language.
- **Defined dev process**: follow the `spec.md → todo.md → implement → tests → build`
  pipeline (see `workflow.md` § PROCESS). Source of truth = `spec.md`.

## Method for scoping an embedded project

1. Explore the existing state (directory, git, files).
2. Check the available toolchain **before** promising a build.
3. Identify an exploitable **reference** (here: Arduino SAM-BA SAMD21).
4. Lock the structuring choices (target MCU, BL type, flash method).
5. Set up the repo structure + a minimal build that compiles, then iterate.

## Code-building method (MANDATED — directive #20)

Strict order when building the code:

1. **Tree first** — create the directory architecture (3 layers):
   - `src/<CPU>/driver/<IP>/driver_<ip>_V<ver>.c` — driver layer, per CPU, per
     peripheral IP, with the **IP version** in the filename (Microchip module code).
   - `src/library/<protocol>/*.c|*.h` — protocol library layer.
   - `src/app/<personality>/*` — application personalities.
   - `include/*.h` — common cross-layer interfaces.
2. **APIs next** — design the headers (*.h): **libraries first, then drivers** (#18).
3. **Implementation last** — write the *.c only once the APIs are settled (#19).

Rationale: interface-first / top-down. Lock structure and contracts before code so the
three layers stay decoupled. IP version codes must be accurate — pull them from the
CMSIS-Atmel component headers / device ATDF (do not invent).

## Implementation strategy (directive #21)

- Implement in **narrow, consistent slices**: **one protocol at a time**, and either
  **one MCU at a time** OR **one driver type at a time across all MCUs** — never a broad
  uncontrolled sprawl.
- Stay **consistent** (same patterns/naming across slices) and **memory-efficient in my
  own working context** (don't load the whole world; focus the active slice).
- **Checkpoint my context ~every 10 min** / at each batch boundary: update `claude/`
  (logbook, learning) and persistent memory so progress survives a context reset.

## Async questions (directive #23)

- Don't block on interactive prompts. Put open questions in root `ask.md` with a
  sensible **default**, proceed with the default, and check `ask.md` for Pierre's
  answers periodically. An answer may change course; adjust then.
- **Always `Read ask.md` immediately before editing it** (directive #25): Pierre edits
  the same file asynchronously to answer. Merge his answers; never overwrite them.
- Track per-feature **code size** in `size-budget.md` (directive #26 / Q2); footprint is
  a first-class constraint — measure with `arm-none-eabi-size` as features land.

## Learning notes (directive #22)

- Keep `claude/learning.md` as a running log of technical/method learnings.

## Lessons (over the course of the project)

- Driver filename uses the **real vendor IP version code** (Q1): Microchip → `U<code>`,
  e.g. `driver_sercom_U2201.c`. SAMD21 codes (CMSIS-Atmel `component/*.h`): sercom U2201,
  nvmctrl U2207, port U2210, gclk U2102, pm U2206, sysctrl U2100, eic U2217, wdt U2203,
  usb U2222, adc U2204, dac U2214, tc U2212, tcc U2213.
- extern/ third-party clones are bulky (Microchip device packs); disk got to 93%.
  Prune `.git` on shallow reference clones; avoid adding more large repos.

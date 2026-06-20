# Learning log

> Running notes on what I learn while working on this project (directive #22).
> Newest at the bottom. Technical insights, gotchas, and method realizations.

## 2026-06-19

- **Microchip versioned-IP model.** Atmel/Microchip MCUs are assembled from reusable
  peripheral IP blocks, each with a module **version code** (`Uxxxx`) exposed in the
  CMSIS-Atmel `component/<ip>.h` headers. Same IP version across different MCUs ⇒ one
  driver file can serve several CPUs. This is exactly why Pierre's tree keys drivers on
  `<IP>/driver_<ip>_V<ver>`. Confirmed SAMD21 codes by grepping the local Arduino pack.

- **Two-ISA portability reality.** AVR (Uno/Mega/AT90*) and ARM Cortex-M share no ISA →
  there is never one universal binary. "Generic" must mean shared **source + interfaces**
  with a thin per-arch driver layer, producing per-target binaries. The driver layer is
  where all divergence lives (SPM vs NVMCTRL/EEFC/FPEC/FTFE; no-VTOR vs VTOR jump).

- **Transport vs protocol are orthogonal.** A clean split: transport = byte stream
  (USART/SPI/I2C/CAN/LIN/USB); protocol/personality = framing+commands on top. This makes
  "N transports × M personalities" combinatorial without code duplication — the reason the
  TAL and the application-personality interfaces are separate.

- **Match the CMSIS pack style to the driver code.** Microchip ships two header styles:
  legacy CMSIS-Atmel (`PORT->Group[].DIRSET.reg`, `SERCOM3->USART.CTRLA.reg`) vs the 2022
  "flat" DFP (`PORT_REGS`, `SERCOM_CTRLA`). Pick the pack matching the code; mixing won't
  compile. We vendored the legacy samd20 pack (`-D__SAMD20J18__`).

- **Cross-ISA proof (ARM ↔ AVR).** The arch-agnostic core (bl_main, transport,
  bl_protocol, crc) + protocol libs (blhex, hexparse) compiled **byte-identical** for both
  arm-none-eabi-gcc (Cortex-M0+) and avr-gcc (ATmega328P, 8-bit Harvard). Only the driver
  layer differs (SERCOM vs USART0; NVMCTRL vs SPM; VTOR jump vs jump-to-0). Keys that made
  it portable: addresses are `uint32_t` and flash access is **always via hal_flash_*** (no
  direct flash pointer derefs in the core — Harvard-safe); `mcu.h` device selector; the
  transport *binding* (which driver + pins) lives in the **port layer**, not the core.
  Makefile parametrized (`SPECS`/`LDEXTRA`) so AVR drops `--specs`/linker-script and adds
  `--section-start=.text=0x7000` (boot section).

- **Cross-CPU driver reuse works — but the IP version label isn't 100% reliable.**
  Bringing up SAMD21 by reusing the SAMD20 drivers: gclk/port/nvmctrl + startup + hal
  compiled **unchanged** (same register layout) — the architecture's payoff. BUT the
  **SERCOM** differs (SAMD21 has a dedicated SYNCBUSY register + 2-bit TXPO + SAMPR) even
  though both packs label it "U2201". Lesson: trust the **register layout**, not just the
  version code; version-collisions across families happen → keep per-CPU driver files when
  registers differ (src/samd21/driver/sercom). Added `include/mcu.h` so drivers include a
  device-selector, not a hardcoded part header.

- **Make recipes run under /bin/sh (dash), not bash.** `printf '\x01'` works in bash but
  dash's printf doesn't grok `\xHH` — it wrote literal text. Use octal `\001` or generate
  binary via `python3` in the recipe. Caught it via `make test-interop` (good that it
  asserted the bytes).

- **Vendor references are heavy.** Cloning Microchip Harmony app repos pulled whole device
  packs (hundreds of MB each); OpenBLT was 1.6 GB. Disk hit 93%. Lesson: shallow-clone,
  drop `.git`, and treat extern/ as study-only — don't let it grow unbounded.

- **Best multi-vendor references found:** OpenBLT (ST/NXP/Atmel, multi-transport, XCP) and
  MCUboot (image format, signing, A/B slots) are the closest in spirit to this project's
  generic + multi-transport goals. ST Open Bootloader (`st-openbl`) is a clean layered
  vendor example mapping protocols to AN3155/3154/4221/4286/3156.

- **Method realization (Pierre's teaching).** Interface-first ordering: tree → APIs(.h),
  libraries before drivers → implementation(.c) last. Forces contracts to be settled
  before code, keeping the three layers decoupled. Plus: implement in narrow consistent
  slices (one protocol / one MCU or one driver-type), checkpoint context periodically,
  and queue questions in ask.md rather than block.

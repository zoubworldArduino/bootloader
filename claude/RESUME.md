# RESUME checkpoint

- **Last active:** 2026-06-20 ~19:30 CEST. Resumed from the +2h pause and continued
  autonomously ("continue ; continue") — added SAME51 then SAML21.
- **Mode:** keep adding CPU support, one MCU per slice, commit on compile-OK + sweep.

## State (24 commits, branch master, author zoubata)
- **10 buildable CPUs / 3 ISAs:** ARM (SAMD20J18, SAMD21G18A, SAMC21G18A, **SAME51J20A**,
  **SAML21J18B**, SAM3X8E/Due, STM32F405RG), AVR (ATmega328P, ATmega2560), RISC-V
  (GD32VF103). + AT32UC3 (AVR32) written but not buildable (no avr32-gcc).
- ARM core spread: M0+ (ARMv6-M), M3, M4, M4F. Flash IPs: NVMCTRL U2207 (SAMD20/21/C21/
  **L21**), **NVMCTRL U2409** (SAME51: 8 KB block erase / 512 B page, cmd in CTRLB),
  EEFC (SAM3X), FPEC (STM32F4), SPM (AVR), FMC (GD32).
- Build matrix: `make TARGET=<t> APP=<arduino|blhex> [TRANSPORT=usart|i2c|spi]`.
- 3 transports (USART/I2C/SPI), personalities, 3 host uploaders (py/c/java), blhex
  protocol; host tests 21/21 + `make test-interop`. Full 10-target sweep green.
- CMSIS per target; `cmsis/core` (4.5, M0+/M3) + `cmsis/core5` (CMSIS_5, M4). The
  `cmsis-header-sam` pack (union style) is the source for SAME51/SAML21.

## Toolchains present: arm-none-eabi-gcc, avr-gcc, riscv64-unknown-elf-gcc, gcc, clang.
## Missing (blocked): avr32-gcc (UC3), xc32 (PIC32-MIPS), xc8 (PIC16), xtensa (ESP32-S3).

## NEXT on resume (pick a buildable CPU, follow the established pattern)
1. **SAME53/54** — trivial SAME51 clone (same U2409 flash, union CMSIS already local in
   cmsis-header-sam). Fastest proof of cross-part driver reuse.
2. **SAML11 (Cortex-M23, ARMv8-M baseline, TrustZone)** — NEW core, BUT the only local
   CMSIS (SAML11_DFP) is **flat register style** (`NVMCTRL_CTRLA` as a plain uint16,
   no `.reg`/`.bit`). Needs flat-style driver variants (bigger job) OR a union-style pack.
   NVMCTRL is U2802 = same CTRLA.CMD/row/page model as U2207, just different struct style.
3. **STM32G431** (M4) — ST G4 FPEC differs from F4; needs ST G4 CMSIS (network / openblt).
4. **NXP MK64F (Kinetis)** — different vendor, FTFE flash; CMSIS local in
   extern/nxp-kinetis-mcuboot. Or WRITE blocked ports (PIC32-MIPS, PIC16, ESP32-S3).

Process reminder: tree→.h→.c; reuse the driver layer where the IP matches (name drivers
by IP/module id, e.g. U2207/U2409); commit on compile-OK + full sweep + `make test`;
author zoubata only (never Claude, never the real emails); update todo.md + size-budget.md.
Watch disk (~8 GB free; build/ is regenerable, `make clean` if tight).

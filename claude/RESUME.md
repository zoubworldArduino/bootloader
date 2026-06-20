# RESUME checkpoint (paused per directive: "pause 2h then continue")

- **Paused at:** 2026-06-20 15:44 CEST. **Resume target:** ~2026-06-20 17:44 CEST (+2h).
  Resume-after epoch: **1781970265**.
- **Then:** continue autonomously ("continue ; continue") — keep adding CPU support.

## State (22 commits, branch master, author zoubata)
- **8 buildable CPUs / 3 ISAs:** ARM (SAMD20J18, SAMD21G18A, SAMC21G18A, SAM3X8E/Due,
  STM32F405RG), AVR (ATmega328P, ATmega2560), RISC-V (GD32VF103). + AT32UC3 (AVR32)
  written but not buildable (no avr32-gcc).
- Build matrix: `make TARGET=<t> APP=<arduino|blhex|gateway> [TRANSPORT=usart|i2c|spi]`.
- 3 transports (USART/I2C/SPI), 3 personalities, 3 host uploaders (py/c/java), blhex
  protocol; host tests 21/21 + `make test-interop`.
- `include/`→`src/include/`, `linker/`→`src/linker/`. CMSIS per target; `cmsis/core`
  (4.5) + `cmsis/core5` (CMSIS_5 for M4). Makefile handles `.S`, `CMSIS_CORE`, `SPECS`.

## Toolchains present: arm-none-eabi-gcc, avr-gcc, riscv64-unknown-elf-gcc, gcc, clang.
## Missing (blocked): avr32-gcc (UC3), xc32 (PIC32-MIPS), xc8 (PIC16), xtensa (ESP32-S3).

## NEXT on resume (pick a buildable CPU, follow the established pattern)
1. **SAME51** (Cortex-M4F) — SERCOM family like SAMC21 (newer-gen GCLK/MCLK/OSCCTRL),
   dual-bank NVMCTRL; reuse SAMC21 clock/sercom pattern, new NVMCTRL variant. CMSIS in
   the zoubata CMSIS-Atmel pack (same source as samd/samc).
2. **STM32G431** (Cortex-M4) — ST, FPEC-like flash (G4 differs from F4); needs ST G4
   CMSIS (fetch when network up, or check extern/openblt).
3. **RP2040** (Pico, M0+) — different (boot2 + XIP flash); or **ESP32-C3** (RISC-V).
4. Or WRITE the blocked ports (PIC32-MIPS, PIC16, ESP32-S3) ready-to-compile.

Process reminder: tree→.h→.c; commit on compile-OK/tests-OK; author zoubata only (never
Claude, never the real emails); update todo.md; run the full sweep + `make test` after.
Watch disk (~8 GB free; build/ is regenerable, clean if tight).

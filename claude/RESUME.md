# RESUME checkpoint

- **Last active:** 2026-06-20 ~20:30 CEST. Session: resumed from the +2h pause, then
  added SAME51, SAML21, Kinetis MK64F by hand; ran 3 parallel agents (worktrees) for
  CAN/LIN transports, ESP32-C3, RP2040; merged all into master (union strategy for the
  additive markdown logs, no conflicts).
- **Mode:** keep adding CPU/transport support, one slice per commit, build+sweep+tests.

## State (master) — 13 buildable CPUs / 3 ISAs, 5 transports
- **ARM (9):** SAMD20J18, SAMD21G18A, SAMC21G18A, SAME51J20A (M4F), SAML21J18B (LP),
  **MK64FN1M0 (NXP Kinetis, M4F)**, SAM3X8E (Due, M3), STM32F405RG (ST, M4), **RP2040
  (Raspberry Pi, M0+)**.
- **AVR (2):** ATmega328P, ATmega2560.  **RISC-V (2):** GD32VF103, **ESP32-C3 (Espressif)**.
- **Written, not buildable:** AT32UC3 (AVR32 — no avr32-gcc).
- **ARM vendors: 4** (Atmel/Microchip, ST, NXP, Raspberry Pi). **RISC-V vendors: 2**
  (GigaDevice, Espressif). ARM cores: M0+/M3/M4/M4F.
- **Flash IPs:** NVMCTRL U2207, NVMCTRL U2409 (block/quad), EEFC, FPEC, **FTFE (FCCOB,
  launch-from-RAM)**, **external QSPI/XIP via ROM funcs (RP2040)**, **external SPI/XIP
  (ESP32-C3, read real / write stub)**, SPM (AVR), FMC (GD32).
- **Transports (5):** USART, I2C, SPI, **CAN (Bosch M_CAN, SAMC21)**, **LIN (SAMC21)**.
  `make TARGET=atsamc21g18a TRANSPORT=can|lin`.
- Full sweep: 13 targets + CAN/LIN = 15 builds green, 0 warning. Host tests 21/21 +
  `make test-interop` (py/c/java) green.

## NEXT options (buildable offline unless noted)
1. **SAME53/54** — trivial SAME51 clone (U2409, union CMSIS local).
2. **Real flash on the external-flash ports:** ESP32-C3 erase/write via ROM SPIFlash
   (cache-off, IRAM); RP2040 make ROM flash calls RAM-resident + a CRC-valid boot2.
3. **SAML11 (M23/TrustZone)** — local CMSIS is FLAT-style → needs flat-style drivers.
4. **STM32G431** (ST G4 FPEC, needs CMSIS) · **Kinetis siblings** (MK22/MK82, same FTFE).
5. Host real serial paths (C Win32, Java jSerialComm); per-MCU docs/PCB matrix.

## Process reminder
tree→.h→.c; reuse the driver layer where the IP matches (name drivers by IP/module id,
e.g. U2207/U2409/FTFE); commit on compile-OK + full sweep + `make test`; author zoubata
only (never Claude as author, never the real emails — trailer Co-Authored-By is fine);
keep third-party headers under their own license + CREDITS.md (never the zoubata header).
Parallel agents: run in `worktree` isolation; subagents can't `git commit` (env policy),
so the main agent commits their staged work and merges. `.gitattributes` union-merges
todo.md/size-budget.md/CREDITS.md. Update todo.md + size-budget.md + RESUME.md each slice.

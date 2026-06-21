# RESUME checkpoint

- **Last active:** 2026-06-21. Big parallel-agent session: added many ports via worktree
  agents (committed + merged by the main agent; subagents can't `git commit` under the
  env policy). `.gitattributes` union-merges todo.md/size-budget.md/CREDITS.md; mcu.h
  conflicts resolved by hand (keep all branches).
- **Mode:** keep widening MCU/ISA/transport coverage; one slice per commit; build+sweep+test.

## State (master) — 19 buildable targets + 5 written-only, 8 architectures
**Buildable (gcc toolchain-verified, full sweep green, 0 warning):**
- ARM (13): SAMD20J18, SAMD21G18A, SAMC21G18A, SAME51J20A, **SAME54P20A**, SAML21J18B,
  SAM3X8E (M3), **SAMV71Q21B (M7)**, MK64FN1M0, **MK66FN2M0**, STM32F405RG, RP2040,
  **nRF52840**.
- AVR (3): ATmega328P, ATmega2560, **AT90USB1287**.  RISC-V (3): GD32VF103, ESP32-C3,
  **CH32V307**.
- ARM cores spanned: **M0+ / M3 / M4 / M4F / M7**. ARM vendors: **5** (Atmel/Microchip,
  ST, NXP, Raspberry Pi, **Nordic**). RISC-V vendors: **3** (GigaDevice, Espressif, **WCH**).
- Transports (5): USART, I2C, SPI, **CAN (M_CAN)**, **LIN** (`TRANSPORT=can|lin` on SAMC21).
- Personalities: arduino (SAM-BA), blhex, gateway, **stk500 (STK500v2, avrdude-compatible,
  host-tested 17/17)**.
- Host uploaders (py/c/java) with REAL serial: C termios+Win32, Java jSerialComm.
- Host test suite: **38 checks** (14 protocol + 7 blhex + 17 stk500).

**Written, NOT buildable here (toolchain absent — documented like AT32UC3):**
- AT32UC3A0512 (AVR32, needs avr32-gcc).
- **AVR32DU32** (modern AVR Dx/USB): objects COMPILE under avrxmega3; link needs avr-gcc ≥12.
- **PIC18F46K50** (PIC18, table-engine flash, needs XC8).
- **dsPIC33CH512MP508** (dsPIC 16-bit DSC, NVMCON flash, needs XC16; requested as "dsPIC32CH").
- **ESP32-S3** (Xtensa LX7, needs ESP-IDF; 1st Xtensa port).

**Flash IPs:** NVMCTRL U2207/U2409, EEFC (SAM3X/SAMV71), FPEC (STM32), FTFE (Kinetis,
launch-from-RAM), ext. QSPI/XIP via ROM (RP2040), ext. SPI/XIP via ROM (ESP32-C3/S3),
SPM (ATmega), NVMCTRL-Dx (AVR Dx), FMC (GD32), TBLWT/EECON (PIC18), NVMCON (dsPIC).

## NEXT options
1. Install toolchains to turn the 5 written ports green: XC8, XC16, ESP-IDF, avr32-gcc,
   avr-gcc ≥12 (finishes AVR32DU32 link).
2. More ARM: STM32G4/F1, nRF52, LPC, RP2350 (M33), PIC32C (M0+/M23/M33).
3. Personalities: stk500, dfu/uf2/hid, xmodem, uds/modbus; USB device stack; autoprobe.
4. Per-MCU docs (docs/mcu/<PART>.md) + PCB compatibility matrix; HW validation (nothing
   tested on real silicon yet).

## Process reminder
tree→.h→.c; reuse the driver layer where the IP matches (name drivers by IP/module id);
commit on compile-OK + full sweep + `make test`; author zoubata only (trailer
Co-Authored-By Claude is fine); third-party headers keep their own license + CREDITS.md.
Parallel agents: `worktree` isolation; subagents CANNOT `git commit` (and cross-worktree
cp/git is sandbox-blocked) — they `git add -A` and the MAIN agent commits + merges. mcu.h
merge conflicts: keep all branches. Update todo.md/size-budget.md/spec.md/RESUME.md.

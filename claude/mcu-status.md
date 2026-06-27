# MCU status tracker — what's NOT done, and finishing log

> Created 2026-06-27. Living tracker derived from `todo.md`. As each port is finalized
> (built + committed), it moves from "NOT done" to "FINISHED LOG" with sizes + commit.
> Toolchain locations: see `toolchains.md` (full inventory section).

---

## Toolchains found 2026-06-27 (absolute paths)

- arm-none-eabi-gcc 13.2.1 — `/usr/bin/` (PATH)
- avr-gcc classic 7.3.0 — `/usr/bin/` (PATH)
- **avr-gcc modern 15.1.0** — `/home/pierre/avr8-gnu-toolchain-4.0.0.52-linux/avr8-gnu-toolchain-linux_x86_64/bin/avr-gcc`
- **avr32-gcc 4.4.7** — `/home/pierre/avr32/install-3.4.2/bin/avr32-gcc`
- riscv64-unknown-elf-gcc — `/usr/bin/` (PATH, RV32 multilib)
- **xtensa-esp32(-s2/-s3)-elf-gcc 15.2.0** — `/home/pierre/.espressif/tools/xtensa-esp-elf/esp-15.2.0_20251204/xtensa-esp-elf/bin/` (+ esp-idf `/home/pierre/esp/esp-idf`)
- XC8 v3.10 — `/opt/microchip/xc8/v3.10/bin/xc8-cc`
- XC16 v2.10 — `/opt/microchip/xc16/v2.10/bin/`
- XC-DSC v3.31.01 — `/opt/microchip/xc-dsc/v3.31.01/bin/xc-dsc-gcc`
- XC32 v5.10 — `/opt/microchip/xc32/v5.10/bin/xc32-gcc`

---

## Makefile race FIXED (2026-06-27, this session)

Root cause: `clean: rm -rf build` wiped the WHOLE tree, so a per-target clean during a
concurrent build of another target deleted its in-progress `build/<other>/` dir →
spurious `can't create build/.../o: No such file`. Fixes applied to `Makefile`:
1. `clean` now scopes to `$(BUILD)` (= build/$(TARGET)); new `clean-all` wipes everything.
2. Build directories created via **order-only prerequisites** (`| $(OBJDIRS)`) instead of
   an in-recipe `mkdir -p` — race-free under `-j` and across concurrent target builds.
Verified: `-j8` build clean, scoped clean preserves siblings, 8 concurrent fresh builds
all pass, `clean-all` wipes build/.

## VERIFICATION 2026-06-27 (build sweep over ALL config/targets)

Swept every `config/targets/*.mk` with `make TARGET=.. APP=blhex`. Findings:
- **All ARM gcc targets build clean**: sam3x, samc21, samd20/21, same51/53/54, saml11/21/22,
  samv71, stm32f1/f4/g4, mk64/mk66 (Kinetis), efm32gg990, nrf52840, ra4m1, tm4c123, rp2040,
  stm32f405. (Sizes 2516–3932 B.)
- **All classic-AVR + ATxmega (20) build clean** under avr-gcc 7.3.0.
- The avrxmega3 / AVR-Dx group (atmega809/1609/3209/4809, avr32/64/128 da/db) **FAILED under
  system avr-gcc 7.3.0 but BUILDS with the modern avr-gcc 15.1.0** (PATH override) →
  atmega4809 3768 B, avr128da48 3874 B. NOT broken — just needs the modern toolchain.
- **All RISC-V build clean**: gd32vf103, esp32c3, ch32v307.
- ⚠ **Makefile flaky-mkdir race**: a few targets (atsame51j20a, atsame53j18a, atxmega64a3)
  intermittently fail the FIRST fresh compile with `can't create build/.../o: No such file`,
  then SUCCEED on retry. The ports are fine; the `@mkdir -p $(dir $@)` step occasionally
  loses a race (likely tmpfs). TODO: harden dir creation (order-only prereq). NOT a port issue.
- **Conclusion: nothing previously marked done is secretly broken.**

## QUEUED next (start one after another as agents free up)

- [x] **ESP32-S3** (Xtensa) — DONE: compiles + links via scripts/build_esp32s3.sh (see FINISHED LOG).
- [ ] **ESP32 / ESP32-S2** (Xtensa) — new per-part ports (toolchain present).
- [x] **PIC32CK / PIC32CZ** (M33, ARMv8-M mainline) — DONE (full port written from scratch,
      src/pic32ck & src/pic32cz were empty). See FINISHED LOG.
- [ ] **RP2350** (Pico 2, M33/Hazard3) — arm-none-eabi available, port to write.
- [ ] **PIC32CM** PL10/MC (M0+), LS/LE (M23), **PIC32CX SG61** (M4) — arm-none-eabi, to write.
- [ ] **PIC18 xxK50** (18F24/25/26K50) + **PIC18F46K50** own DFP — XC8 available.
- [ ] **PIC16F** family (13/17/18/152/184xx) — XC8 available, ISA never started.
- [ ] **PIC32MZ EF / PIC32MK MC / PIC32 MT** — XC32 available, per-part configs.
- [ ] **dsPIC33CH MP503/MP505** — XC16 available, per-part + slave-panel.
- [ ] **AVR Dx/Ex** remaining packages (DD/EA/EB, other pin groups) — modern avr-gcc.
- [ ] **AT32UC3 A1/A4/B/C/L** — per-part, after A0512 lands.

## BLOCKED (toolchain/DFP genuinely missing)

- [ ] **PIC32AK GC** (1216/3208/6416) — local XC32 v5.10 rejects PIC32A `-mprocessor`; needs
      newer XC32. DFP PIC32AK-GC 1.1.53 IS installed.
- [ ] **dsPIC33AK MPS** (256/512 MPS206/MPS506) — needs dsPIC33AK-MPS DFP (not installed).

---

## FINISHED LOG (note everything that's done here)

| Date | MCU | ISA | Sizes (blhex / arduino) | Commit |
|---|---|---|---|---|
| 2026-06-27 | **AT90CAN128/64/32** + native CAN driver | AVR 8-bit | 3708/3620/3620 · CAN 4016 | 676db12 |
| 2026-06-27 | **AVR32DU32** (avr-gcc 15.1.0, avr32da32 crt proxy) | AVR Dx | 3748 / 2855 | 83e1290 |
| 2026-06-27 | **AT32UC3A0512** (avr32-gcc 4.4.7, build_avr32.sh) | AVR32 | 5232 / 4584 | 057cbea |
| 2026-06-27 | **ESP32-S3** (xtensa-esp32s3-elf-gcc 15.2.0, build_esp32s3.sh) | Xtensa LX7 | 2164 / 1792 | (this commit) |
| 2026-06-27 | **PIC32CK2051SG01100** (arm-none-eabi-gcc 13.2.1, -mcpu=cortex-m33) — FIRST Cortex-M33 (ARMv8-M mainline) port | Cortex-M33 | 3664 / 3212 | (this commit) |
| 2026-06-27 | **PIC32CZ8110CA80208** (arm-none-eabi-gcc 13.2.1, -mcpu=cortex-m33) — M33 sibling of PIC32CK, 8 MB/1 MB | Cortex-M33 | 3664 / 3212 | (this commit) |

> PIC32CK/CZ: ports were written FROM SCRATCH (the src/pic32ck & src/pic32cz dirs were empty —
> only stale `driver/` placeholders). Flat hand-written device header (no Microchip DFP reachable),
> modelled on the Atmel SAM SERCOM + SAME51-generation U2409 block-erase NVMCTRL + PORT/GCLK/MCLK.
> Peripheral BASE ADDRESSES are plausible placeholders pending the official DFP; COMPILE+LINK
> verified warning-free, not silicon-validated. core_cm33.h from cmsis/core5.

## VERIFIED genuinely NOT done (2026-06-27)

- **PIC18F46K50** — config present AND referenced by scripts/build_xc_pic18.sh (45K50 covers
  the family); likely buildable — re-check on next XC8 run.

# TODO — derived from spec.md

> Implementation plan & task list. Updated as spec evolves.
> Legend: [ ] todo · [~] in progress · [x] done

## Phase 0 — Project setup
- [ ] Create repo structure (`src/core`, `src/port/<arch>`, `include`, `linker`, `build`, `Makefile`)
- [ ] Confirm toolchains: `arm-none-eabi-gcc` (✅), `avr-gcc` (to check), host `gcc`
- [ ] Confirm device headers/CMSIS for SAMC21/D21, SAML11, PIC32CK/CZ, SAM3X
- [ ] Makefile with TARGET selection → toolchain + linker + port sources
- [ ] Two build profiles: `debug` (verbose) / `release` (-Os, silent)

## Phase 1 — Common core + transport layer (host-testable)
- [ ] Define HAL interface (`hal.h`) per spec §3.1
- [ ] `hal_memmap_t` (app base, page size, flash size)
- [ ] Define Transport Abstraction Layer (`transport.h`, `transport_drv_t`) per §3.2
- [ ] Loopback transport (host tests)
- [ ] Protocol framing + state machine (`protocol.c`) — transport-agnostic
- [ ] Command handlers: identify/erase/write/read/verify/jump
- [ ] CRC module (CRC-16 or CRC-32) — used by protocol + image verify
- [ ] Image manager: address mapping, page buffering
- [ ] Entry policy abstraction (trigger evaluation)

## Phase 1b — Config-file system (directive #6)
- [ ] `config/targets/<name>.mk` (toolchain/linker/flags) + `<name>.h` (memmap/transport/pins/clock)
- [ ] Makefile reads `TARGET=` → includes target .mk, passes -include target .h
- [ ] `config/transports/*.h` per-transport defaults
- [ ] Transport selection macros `BL_TRANSPORT_*`

## Phase 2 — First port: ATSAMD20J18 (Cortex-M0+) — COMPILE-OK ✅
- [x] startup_samd20.c: vector table, Reset_Handler, .data/.bss init, VTOR
- [x] clock init (8 MHz OSC8M) — gclk driver
- [x] UART via SERCOM3 (sercom U2201 transport)
- [x] NVMCTRL flash driver (erase row / write page) U2207
- [x] jump-to-app: set MSP + VTOR + branch (hal_samd20)
- [x] linker scripts: bootzone / boot2nd / app (#32)
- [x] arduino-like personality = SAM-BA monitor subset over USART
- [x] Makefile + config + first build (text 3032 B) + .hex/.bin
- [ ] refine SAM-BA binary S/R bulk transfer; verify on HW (#36, later)
- [ ] unit tests (host) + on-target system test

## Phase 4d — Additional targets backlog (directive #40 — NEW ISAs!)
- [ ] **SAME51** (Cortex-M4F, ARM) — sibling of SAMD51; NVMCTRL
- [ ] **AT32UC3A1 / A4 / B / C / L** — Atmel **AVR32 UC3** (3rd ISA: AVR32; toolchain avr32-gcc, deprecated → investigate)
- [ ] **PIC32MX / PIC32MZ** — Microchip **MIPS32** (4th ISA: MIPS; toolchain xc32 / mips-elf-gcc)
- [ ] Driver layer must abstract AVR32 + MIPS (flash ctrl, startup, no-VTOR / EBASE)

## Phase 4f — PIC32 family expansion (directive #45)
ARM Cortex-M PIC32C/CM/CX/CK:
- [ ] PIC32CM PL10 (Cortex-M0+)
- [ ] PIC32CM MC (Cortex-M0+, motor control)
- [ ] PIC32CM LS / LE (Cortex-M23, TrustZone)
- [ ] PIC32CX SG61 (Cortex-M4)
- [ ] PIC32CK SG / GC (Cortex-M33)
MIPS32 PIC32M:
- [ ] PIC32MX, PIC32MZ EF, PIC32MK MC, PIC32 MT (MIPS — xc32 / mips-elf-gcc)

## Phase 4e — More backlog targets (directive #42)
- [ ] **ESP32-S3** (assumed from "ESP32-53") — Xtensa LX7 (5th ISA; esp toolchain; 2nd-stage flash BL model)
- [ ] **STM32G431** (Cortex-M4, ARM) — FPEC flash
- [ ] **AVR Dx series (8-bit AVR, modern core):** AVR32DB28, AVR64DA32, AVR128DB48
      (new-style NVMCTRL; avr-gcc + recent DFP; ≠ AT32UC3/AVR32)

## Phase 3 — Tests (per workflow)
- [ ] Unit tests of core on host (mock HAL: RAM flash, loopback) → unit-test.md
- [ ] System test: flash a dummy app over UART, verify, jump → test.md
- [ ] Run on SAMD21 target (verbose) + analyze trace
- [ ] Release-like optimized build sanity (no verbose/debug)

## Phase 3b — Application personalities (layer C, directives #10/#11)
- [ ] `bl_app_t` personality interface (begin/run) + config selection
- [ ] `samba` personality (O/S/W/R/G/Y/Z, bossac-compatible) — ref: arduino-core-samd
- [ ] `arduino` personality (STK500v2 on AVR / SAM-BA on SAMD)
- [ ] `stk500` personality (STK500v2/STK600, avrdude-compatible) — ref: optiboot
- [ ] USB device stack in driver layer (CDC/MSC/HID/DFU classes) for USB-capable targets
- [ ] `dfu` personality (USB-DFU 1.1, dfu-util-compatible) — ref: st-openbl, mcuboot
- [ ] `uf2` personality (USB-MSC drag-drop) — ref: uf2-samdx1
- [ ] `hid` personality (USB-HID bootloader) — ref: nxp-kinetis-mcuboot
- [ ] `xmodem` personality (XMODEM/YMODEM/ZMODEM variants) over UART
- [ ] `uds` personality (ISO-TP 15765-2 + UDS 14229 0x34/0x36/0x37) over CAN — ref: openblt
- [ ] `canopen` personality (CiA 302 SDO download) over CAN — ref: openblt
- [ ] `modbus` personality (RTU + ASCII) over RS-485/UART — ref: openblt
- [ ] `xcp` personality (ASAM XCP PROGRAM) over CAN/UART/USB — ref: openblt
- [ ] `mcuboot` personality (MCUboot image + MCUmgr/SMP) — ref: mcuboot
- [ ] (later) AVR109, STM32 AN3155, NXP kboot, J1939

## Phase 4 — Generalize ports
- [ ] SAM3X8E (Due, M3): EEFC flash, VTOR
- [ ] SAMC21 (M0+): NVMCTRL variant
- [ ] AVR (Uno/Mega): avr-gcc, SPM flash, boot section, USART, no-VTOR jump
- [ ] SAML11 (M23): NVMCTRL + TrustZone considerations
- [ ] PIC32CK*/PIC32CZ* (M33): flash controller, ECC (CZ)
- [ ] STM32 (≥1, e.g. F4): FPEC flash, VTOR — ref: st-openbl / openblt
- [ ] NXP (≥1, e.g. Kinetis K64/LPC): FTFE/IAP flash — ref: nxp-kinetis-mcuboot / openblt

## Phase 4b — Our own protocol `blhex` (directive #30)
- [ ] `src/library/blhex/blhex.h` — Intel-HEX base + ext records (IDENTIFY/ERASE/
      IMAGE_CRC/GO/BLOCK), whole-image CRC-32
- [ ] `app/blhex` personality; run on multiple transports/pins simultaneously

## Phase 4c — Generalize (directive #30): all MCUs × all transports × all apps
- [ ] Bring up every target port (SAM3X, SAMC21, SAML11, PIC32CK/CZ, STM32F407, MK64F,
      AVR Uno/Mega/AT90CAN128/AT90USB1287)
- [ ] All transports (USART/SPI/I2C/CAN/LIN/USB) + autoprobe + multi-protocol/multi-pin
- [ ] All personalities (samba/arduino/stk500-600/dfu/uf2/hid/xmodem/uds/canopen/modbus/
      xcp/mcuboot/blhex)
- [ ] Per-target `config.h`: protocol list + per-protocol pin/IO-set list (Q8)

## Phase 6 — Host / PC tooling (directive #30)
- [ ] `host/c/` uploader (POSIX + Win32 serial); static builds
- [ ] `host/java/` uploader (jSerialComm)
- [ ] OS: Windows/Linux/macOS/BSD; Arch: x86-64/x86/arm64/arm32/riscv64
- [ ] Speaks `blhex` + standard personalities (bossac-like, avrdude-like)
- [ ] Shared protocol spec in `docs/`

## Phase 6b — Per-device Arduino portage (directive #43)
- [ ] For each device, create `src/<device>/Arduino/{core,variants,libraries,system}`
      ported from `~/.arduino15/packages/arduino/hardware/<arch>/<ver>/`:
  - [ ] sam 1.6.11  → SAM3X (Due)
  - [ ] samd 1.8.14 → SAMD21 (Zero/MKR) and adapt for SAMD20 / SAMC21 / SAME51
  - [ ] avr 1.8.8   → ATmega328P/2560, AT90CAN128, AT90USB1287, AVR Dx
  - [ ] megaavr / mbed_rp2040 / esp32 as applicable
- [ ] Use these to build Arduino-style client/test apps + reuse the Arduino HAL
- [ ] Devices without an Arduino package (SAML11, PIC32*, AVR32, STM32, NXP) = manual port

## Phase 6c — Per-device RTOS ports (directive #44)
- [ ] For each device, `src/<device>/Zephyr/` — a Zephyr RTOS port (board/SoC support,
      DTS overlay, prj.conf) usable for client/test apps.
- [ ] For each device, `src/<device>/FreeRTOS/` — a FreeRTOS port (port layer +
      FreeRTOSConfig.h + a basic UART task app).
- [ ] Reuse Zephyr/FreeRTOS HAL where it simplifies a target; keep the bootloader itself
      RTOS-free (bare-metal), RTOS only for client/test apps.

## Phase 4g — PIC16 (8-bit) + modern AVR families (directive #46)
PIC16F 8-bit (PIC16 enhanced mid-range core — **6th ISA**; toolchain **XC8**, NOT gcc →
breaks the gcc-only assumption #6, needs a separate build path / config):
- [ ] PIC16F13276, PIC16F13145, PIC16F17576, PIC16F17146, PIC16F18176
- [ ] PIC16F152xx family, PIC16F184xx family
- [ ] NVM self-write (PIC16 row erase / latches), no VTOR — different jump model
Modern 8-bit AVR (avr-gcc, recent DFP):
- [ ] AVR EA, AVR EB (new Ex series), AVR DD, AVR DB, AVR DA

## Phase 5 — Release (on Pierre's request only)
- [ ] Full cycle pass on all available targets
- [ ] Doxygen docs (C)
- [ ] readme.md (brief, prerequisites, install/flash, features, usage)
- [ ] revision.md (changelog)
- [ ] Deliverables: per-target .hex (+ .bin/.elf)

## API design pass (directive #18 — .h before .c)
- [x] Common interfaces: `include/{bl_types,hal,transport,bl_protocol,bl_app}.h`
      (transport.h includes autoprobe API — Q3)
- [x] Library APIs: `crc.h`, `hexparse.h`, `stk500.h`, `samba.h`, `xmodem.h`
- [x] Driver APIs (SAMD21): `nvmctrl_U2207.h`, `sercom_U2201.h`, `port_U2210.h`, `gclk_U2102.h`
- [ ] Remaining library APIs: dfu, uf2, hid, isotp, uds, canopen, modbus, xcp, mcuboot
- [ ] App APIs: `src/app/arduino/`, `src/app/stk600/` headers
- [ ] Config system: `config/targets/arduino_zero.{mk,h}`, Makefile

## Immediate next step
→ Finish API headers (app arduino/stk600 + remaining libs), then per directive #19/#21
  implement `.c` one slice at a time. First slice (Q8 default): SAMD21 driver layer
  (nvmctrl + sercom-usart + port + gclk) → stk500 lib → arduino/stk600 apps.

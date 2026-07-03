# Specification — Generic Bootloader

> Source of truth. Fed by Pierre's directives, drives `todo.md` and implementation.
> Status: **draft v0.4** (2026-06-21).

## 1. Objective

A **portable, layered bootloader** that runs on heterogeneous microcontrollers from a
single codebase, producing one binary per target. It receives a firmware image over one
of **several selectable communication transports**, writes it to flash, verifies it, and
jumps to the application. The behavior is provided by **selectable bootloader
applications (personalities)** — e.g. an Arduino-protocol-compatible app, an
STK500-compatible app, a SAM-BA app, etc. Build environment: **GCC + Makefiles +
per-target config files**.

## 2. Supported targets (directive #5)

Status legend: ✅ built (toolchain-verified) · 📝 written, not buildable (toolchain
absent) · 📋 planned.

| MCU | Vendor | Core | ISA | Flash driver | Status |
|---|---|---|---|---|---|
| ATmega328P | Microchip (Atmel) | AVR | AVR 8-bit | SPM | ✅ |
| ATmega2560 | Microchip (Atmel) | AVR | AVR 8-bit | SPM (FAR/RAMPZ) | ✅ |
| **AVR32DU32** | Microchip | AVR Dx (avrxt) | AVR 8-bit | NVMCTRL (Dx) | ⏳ (USB-capable; new) |
| AT90CAN128 / AT90USB1287 | Microchip (Atmel) | AVR | AVR 8-bit | SPM | 📋 |
| SAMD20J18 | Microchip (Atmel) | Cortex-M0+ | ARMv6-M | NVMCTRL U2207 | ✅ |
| SAMD21G18A | Microchip (Atmel) | Cortex-M0+ | ARMv6-M | NVMCTRL U2207 | ✅ |
| SAMC21G18A | Microchip (Atmel) | Cortex-M0+ | ARMv6-M | NVMCTRL U2207 | ✅ (CAN/LIN) |
| SAML21J18B | Microchip (Atmel) | Cortex-M0+ | ARMv6-M | NVMCTRL U2207 | ✅ |
| SAME51J20A | Microchip (Atmel) | Cortex-M4F | ARMv7E-M | NVMCTRL U2409 | ✅ |
| SAM3X8E (Due) | Microchip (Atmel) | Cortex-M3 | ARMv7-M | EEFC | ✅ |
| SAML11 | Microchip (Atmel) | Cortex-M23 | ARMv8-M | NVMCTRL (flat) | 📋 |
| STM32F405RG | STMicroelectronics | Cortex-M4 | ARMv7E-M | FPEC | ✅ |
| MK64FN1M0 | NXP (Freescale) | Cortex-M4F | ARMv7E-M | FTFE (FCCOB) | ✅ |
| RP2040 | Raspberry Pi | Cortex-M0+ | ARMv6-M | ext. QSPI/XIP (ROM) | ✅ |
| GD32VF103 | GigaDevice | Bumblebee | RISC-V RV32IMAC | FMC | ✅ |
| ESP32-C3 | Espressif | RISC-V | RV32IMC | ext. SPI/XIP | ✅ |
| AT32UC3A0512 | Microchip (Atmel) | AVR32 (UC3) | AVR32 | FLASHC | ✅ (avr32-gcc) |
| **PIC18F45K50 + K/Q big list** | Microchip | PIC18 | PIC 8-bit | TBLWT/EECON (USB) | ✅ (XC8) |
| **PIC16F1 big list (~65)** | Microchip | PIC16F1 | PIC 8-bit | flash-write engine | ✅ (XC8) |
| **PIC24 F/H/E** | Microchip | PIC24 | PIC 16-bit | NVMCON + NVMKEY | ✅ (XC16) |
| **dsPIC33CH / 33F / 33E / 33CK / 33AK** | Microchip | dsPIC DSC | dsPIC 16-bit | NVMCON (+NVMKEY) | ✅ (XC16 / XC-DSC) |
| **PIC32MX / PIC32MM** | Microchip | MIPS32 (M4K / microMIPS) | MIPS32 | NVMCON + NVMKEY | ✅ (XC32) |
| PIC32CK / PIC32CZ | Microchip | Cortex-M33 | ARMv8-M | NVMCTRL-class | ✅ (compile/link) |
| ESP32 / ESP32-S3 | Espressif | Xtensa LX6/LX7 | Xtensa | ext. SPI/XIP | ✅ (xtensa-esp gcc) |

**Full buildable target list: `docs/supported-mcus.md` = 177 targets (auto-generated
2026-07-03), one row per CPN with core/ISA, toolchain and real `.text` size.** Built
across 9 toolchain suites: arm-none-eabi, avr-gcc, avr32-gcc, riscv64-elf, xtensa-esp,
and Microchip XC8 / XC16 / XC32 / XC-DSC (the XC ports build via `scripts/build_xc_*.sh`,
outside the gcc `make` sweep). Original directive-#9 minimum (Atmel/Microchip, ST, NXP)
met and far exceeded: Raspberry Pi, GigaDevice, Espressif, WCH, Nordic, Silicon Labs, TI,
Renesas, STMicroelectronics.

**Constraint:** AVR, ARM, RISC-V, AVR32, PIC (8/16-bit), MIPS32, dsPIC and Xtensa share
no ISA → no universal binary. Portability is by architecture, not a fat binary.

## 3. Architecture — three layers (directive #10)

Explicit layering: a **driver layer** turning register accesses into a common API for
elementary actions; a **protocol layer** handling the protocol abstractly once
configured; an **application layer** implementing bootloader behavior via **selectable
applications (personalities)**.

```
+=================================================================+
| (C) APPLICATION LAYER  — bootloader behavior / personalities    |
|     selectable app: Arduino-proto | STK500 | SAM-BA | DFU | UF2  |
|     orchestrates: entry policy, session flow, which protocol     |
+=================================================================+
| (B) PROTOCOL LAYER  — abstract, post-configuration               |
|     framing, command set, CRC, image manager (addr map/buffer)   |
|     transport-agnostic & MCU-agnostic                            |
+=================================================================+
| (A) DRIVER LAYER  — registers -> common API, elementary actions  |
|   HAL (per MCU): clock, flash erase/write/read, jump, led, memmap |
|   TAL (per transport): init/getc/putc/data_ready  (USART/SPI/I2C/ |
|                        CAN/LIN/USB), pin mux & instance by CONFIG |
+=================================================================+
            ^ per-target CONFIG selects MCU port, transport(s), app
```

Design rules:
- Each layer depends only on the API of the layer below (no register access above (A)).
- A new MCU = new driver-layer port only. A new transport = new TAL driver only.
  A new wire protocol / behavior = new application personality only.
- Application personalities are compile-time selectable (config), optionally
  multiple compiled-in with runtime selection later.

### 3.1 (A) Driver layer — HAL interface (per MCU/arch port)

```c
void  hal_clock_init(void);
void  hal_flash_erase(uint32_t addr, uint32_t len);
void  hal_flash_write(uint32_t addr, const uint8_t *data, uint32_t len);
void  hal_flash_read (uint32_t addr, uint8_t *data, uint32_t len);
bool  hal_entry_trigger(void);          // stay in bootloader?
void  hal_jump_to_app(uint32_t app_base);
void  hal_led(bool on);
const hal_memmap_t *hal_memmap(void);   // app base, page size, flash size
```

### 3.1bis (C) Application layer — personality interface

```c
typedef struct {
  const char *name;                 // "arduino", "stk500", "samba", ...
  void (*begin)(void);              // setup for this personality
  void (*run)(void);               // main loop: drive protocol+commands
} bl_app_t;
// Selected by config: BL_APP_ARDUINO / BL_APP_STK500 / BL_APP_SAMBA ...
// The app uses the protocol layer (B) + driver layer (A); it owns the
// behavior (handshake, command semantics, timeouts, jump policy).
```

### 3.2 (A) Driver layer — Transport Abstraction Layer (TAL) — directive #6

Each transport is a driver implementing a uniform contract; the active transport(s)
are chosen by the per-target config (incl. pin mux & peripheral instance).

```c
typedef struct {
  const char *name;
  void (*init)(const transport_cfg_t *cfg);
  int  (*getc)(void);            // -1 if no byte available
  void (*putc)(uint8_t c);
  bool (*data_ready)(void);      // poll
  void (*flush)(void);
} transport_drv_t;
```

- Transport is **byte-stream oriented**; the update protocol runs on top, transport-agnostic.
- Multiple transports may be compiled in and probed at startup (first active wins),
  or a single one selected by config (default).
- `transport_cfg_t` carries: peripheral instance, pin mux, baud/bitrate, address (I2C/CAN id).
- **Autoprobe (opt-in, `BL_FEATURE_AUTOPROBE`, answer to Q3):** the config provides a
  list of `transport_candidate_t` = (driver, pin-mux/cfg) — e.g. USART@PA00/PA01,
  USART@PB00/PB01, I2C@altpins. At boot, `transport_autoprobe()` calls each driver's
  optional `probe()` within a time window and keeps the first that detects a host;
  falls back to the first candidate otherwise. Opt-in due to code-size cost.

### 3.3 Config-file system — directive #6

Per-target config addresses everything variable. Proposed layout:

```
config/
  targets/
    arduino_zero.mk     ← MCU, arch, toolchain, linker, flags  (Make-included)
    arduino_zero.h      ← compile-time: memmap, transport sel, pin mux, clock
    arduino_uno.mk / .h
    atsamc21.mk / .h
    ...
  transports/
    usart.h  spi.h  i2c.h  can.h  lin.h  usb_cdc.h   ← per-transport defaults
```

- `make TARGET=arduino_zero` includes `config/targets/arduino_zero.mk` (selects
  `arm-none-eabi-gcc`, linker script, port dir) and compiles with `arduino_zero.h`
  defining `BL_TRANSPORT_*`, `BL_APP_BASE`, `BL_PAGE_SIZE`, pin macros, clock freq.

## 4. Transports — current + candidates (directive #6, #7)

### 4.1 Requested (directive #6)
USART, SPI (slave/target), I2C (slave/target), CAN (+CAN-FD), LIN, USB.

### 4.2 Candidate transports to add later (see §candidate analysis)
RS-485/Modbus-RTU, single-wire UART, USB-DFU, USB-MSC/UF2, 1-Wire, I3C, SD/SDIO
(file load), QSPI/external flash load; wireless: BLE, Wi-Fi/Ethernet (TFTP/HTTP OTA),
LoRaWAN, NB-IoT/GSM, NFC, 802.15.4/Thread.

### 4.3 Candidate wire/update protocols (on top of a transport)
DFU (USB std), UF2 (drag-drop), STK500v2 (AVR/avrdude compat), SAM-BA (SAM compat),
XMODEM/YMODEM, Intel-HEX/S-record streaming, MCUboot/SMP, CAN: ISO-TP+UDS / CANopen-SDO,
Modbus.

### 4.4 Application personalities catalog (directive #10, #11)

Each personality is an application-layer module implementing a standard host-side
protocol so existing tools work unchanged.

**Planned (locked, directives #11/#12):**

| Personality | Standard / host tool | Transport(s) | Targets | Reference in extern/ |
|---|---|---|---|---|
| `samba` | SAM-BA monitor (O/S/W/R/G/Y/Z) / `bossac` | UART, USB-CDC | SAM, SAMD, SAM3X | arduino-core-samd, mchp-harmony-* |
| `arduino` | Arduino IDE upload (= STK500v2 on AVR; SAM-BA on SAMD; Caterina/AVR109 on USB AVR) | UART, USB-CDC | AVR, SAMD | optiboot, arduino-core-avr |
| `stk500` | STK500v2 / **STK600** (Atmel ISP, `avrdude -c stk500v2/stk600`) | UART | AVR | optiboot/stk500boot |
| `dfu` | **USB-DFU** (USB-IF DFU 1.1 class) / `dfu-util` | USB (DFU) | USB-capable¹ | st-openbl, mcuboot |
| `uf2` | **USB-UF2** (Microsoft, drag-drop) | USB-MSC | USB-capable¹ | uf2-samdx1 |
| `hid` | **USB-HID bootloader** (vendor HID report frames) | USB-HID | USB-capable¹ | nxp-kinetis-mcuboot |

¹ USB-capable targets: Due, Zero, SAMD21, PIC32CK/CZ, STM32, NXP, and **AT90USB1287**
(USB-capable AVR — Atmel FLIP/DFU). **Not** AVR Uno/Mega/AT90CAN128 (no USB controller).
AT90CAN128 instead carries an on-chip **CAN** controller → enables the `uds`/`canopen`/
`xcp` CAN personalities on AVR (ref: Atmel AVR070/AVR071 CAN bootloader). USB
personalities require a **USB device stack** in the driver layer (TAL): CDC for
`samba`/`arduino`, MSC for `uf2`, HID for `hid`, DFU class for `dfu`. The MCU-independent
stack (`src/library/usb/`) is now wired on **4 distinct controller IPs**: the shared SAM
USB driver (SAMD21 + SAME5x + SAML21), SAM3X8E **UOTGHS** (Arduino Due), and the Microchip
**FS-USB (BDT)** driver on PIC32MM. usb-dfu / usb-uf2 / usb-hid apps build on these.

**Planned — bus/industrial & serial (directive #13):**

| Personality | Standard / host tool | Transport(s) | App variants | Reference in extern/ |
|---|---|---|---|---|
| `uds` | ISO-TP (ISO 15765-2) + UDS (ISO 14229) services 0x34/0x36/0x37 | CAN / CAN-FD | flash vs RAM, fixed vs flexible RID | openblt |
| `canopen` | CANopen (CiA 302, SDO block download) | CAN | CiA 302 vs raw SDO | openblt |
| `modbus` | Modbus RTU & ASCII (file/register download) | RS-485 / UART | RTU and ASCII variants | openblt |
| `xcp` | XCP (ASAM MCD-1) PROGRAM services | CAN / UART / USB / TCP | per-transport XCP | openblt |
| `mcuboot` | MCUboot image + MCUmgr/SMP | UART / CAN / BLE / UDP | signed/unsigned, A/B slots | mcuboot |
| `xmodem` | XMODEM / YMODEM / ZMODEM | UART / any byte stream | one variant per X/Y/Z | (generic) |

Note: a single personality module may expose **several application variants** (e.g.
`xmodem` → XMODEM/YMODEM/ZMODEM; `uds` → fixed vs flexible request-id) selected by config.

**Candidate standards (not yet scheduled):**

| Standard | Host tool | Transport | Notes |
|---|---|---|---|
| AVR109 / AVR911 (AVRProg "butterfly") | avrdude `-c avr109` | UART/USB-CDC | classic AVR self-prog serial |
| AVR910 | avrdude `-c avr910` | UART | older AVR ISP-over-serial |
| Intel-HEX / S-record streaming | terminal scripts | UART | line-based |
| STM32 system bootloader | stm32flash / CubeProg | UART(AN3155)/CAN(AN3154)/I2C(AN4221)/SPI(AN4286)/USB-DFU(AN3156) | ST de-facto standard |
| NXP MCUBOOT / "kboot" | blhost / KinetisFlashTool | UART/SPI/I2C/USB-HID/CAN | NXP command-packet framing |
| J1939 | J1939 tools | CAN | heavy-duty vehicles |
| ESP SLIP (esptool) | esptool | UART | Espressif (out of current target set) |

Architecture note: personalities reuse the protocol layer primitives (framing, CRC,
image manager) and the driver layer (flash/transport); only the command grammar and
session flow differ per personality.

### 4.5 Our own protocol — `blhex` (directive #30, Q6)

An **Intel-HEX-like ASCII line protocol** with extensions, managing address/size/data/
CRC, easy to drive from any terminal/host and trivial to parse small.

- **Base:** standard Intel-HEX records are accepted (data `00`, EOF `01`, ext-linear-addr
  `04`) so existing HEX files work (reuses `src/library/hexparse`).
- **Extensions (new record types in the user range):**
  - `0xA0 IDENTIFY` → device replies CPU id, flash size, page/erase size, app base.
  - `0xA1 ERASE` (addr,len) → erase a region.
  - `0xA2 IMAGE_CRC` (addr,len,crc32) → set/verify expected CRC over a range.
  - `0xA3 GO` (addr) → jump to application.
  - `0xA4 BLOCK` (addr,size,data…,crc16) → binary-efficient data block (optional).
- **Integrity:** per-line Intel-HEX checksum (compat) **plus** whole-image **CRC-32**
  (Q5). Optional per-block CRC-16 on `0xA4`.
- **Multi-instance:** runs **simultaneously on multiple pins/transports** (Q6/Q8) — one
  `blhex` engine per active transport.
- Lib: `src/library/blhex/` (`blhex.h` parser/emitter on top of hexparse + crc).

## 11. Host / PC tooling (directive #30)

The uploader that talks to the bootloader from a computer.

- **Three implementations**, same protocol & CLI semantics:
  - **C** — small, portable (POSIX + Win32 serial), static binaries.
  - **Java** — JVM, portable, jSerialComm for serial.
  - **Python** — `pyserial`, scriptable, easiest to extend (directive #51).
- **OS targets (top 5):** Windows, Linux, macOS, *BSD, (Android/Termux best-effort).
- **Arch targets (top 5):** x86-64, x86, arm64 (aarch64), arm32, riscv64 (best-effort).
- **SBC host platforms (directive #31):** Raspberry Pi **Zero / 2 / 3 / 4 / 5** and main
  competitors — BeagleBone, Orange Pi, Banana Pi, Radxa/Rock Pi, Odroid, NVIDIA Jetson —
  i.e. arm32/arm64 Linux hosts running the C/Java uploader over USB-serial/GPIO-UART/I2C/
  SPI. (Bare-metal bootloader *on* these SBCs = open, ask.md Q9.)
- **Also as MCU targets (backlog):** RP2040 / RP2350 (Raspberry Pi Pico).
- **Transports (host side):** serial/USART (first), then USB-CDC/HID/DFU, CAN (SocketCAN),
  I2C/SPI via adapters.
- **Features:** identify, erase, program (HEX/`blhex`/bin), verify (CRC), go; speaks our
  `blhex` and the standard personalities (samba/bossac-style, stk500/avrdude-style).
- **Layout:** `host/c/` and `host/java/`, sharing the protocol definition in `docs/`.

## 5. Functional requirements

- **FR1** Decide bootloader vs app (trigger policy, D4).
- **FR2** Run app: relocate VTOR (ARM) / leave boot section (AVR), set SP, jump.
- **FR3** Communicate over the configured transport(s).
- **FR4** Parse a framed command protocol with CRC (transport-agnostic).
- **FR5** Commands: identify, erase, write page, read page, verify (CRC), reset/jump.
- **FR6** Write image to app flash via per-MCU flash driver.
- **FR7** Verify integrity (CRC) before allowing jump.
- **FR8** Fit within the reserved bootloader region per target.

## 6. Non-functional requirements

- **NFR1** No dynamic allocation; bounded RAM (fits ATmega328P: 2KB RAM).
- **NFR1b** **Code size is a first-class constraint** (Q2). Composed cost = base
  (~4 KB) + per-transport + per-personality; each increment is documented and measured
  in `size-budget.md`. Favor low-footprint implementations; unused features never link.
- **NFR2** Common core + protocol compile unchanged across ports & transports.
- **NFR3** Two build profiles: debug+verbose / release (`-Os`, silent).
- **NFR4** No lock-ups; watchdog-friendly.
- **NFR5** Host-unit-testable core (mock HAL + loopback transport).
- **NFR6** New transport = add one `transport_drv_t` + config, no core change.

## 7. Build & test strategy

- **Per-target builds**: `make TARGET=<name>` → config selects toolchain
  (`avr-gcc` / `arm-none-eabi-gcc`), linker, port, transport(s), flags.
- **Toolchain auto-detection** (optional, on top of the plain Makefile flow): a **CMake**
  layer (`CMakeLists.txt`, `docs/cmake-autodetect.md`) and a **GNU autoconf** layer
  (`configure.ac`, `docs/autoconf-detect.md`) both probe all 9 toolchain suites
  (arm/avr/riscv/avr32/xtensa/xc8/xc16/xc32/xc-dsc), drive the existing `make TARGET=` flow,
  and skip absent suites. The Microchip XC ports stay on `scripts/build_xc_*.sh`.
- **Unit tests**: core compiled on host with mock HAL + loopback transport
  (`unit-test.md`).
- **System tests**: end-to-end flashing per target, emulated where possible, real HW
  where available (`test.md`).

## 8. Confirmed environment

- Toolchains: `arm-none-eabi-gcc` 13.2.1, `avr-gcc` 7.3.0, `avr-objcopy`, `avrdude`,
  `openocd`, host `gcc`, `make`. No QEMU/simavr (emulation TBD).
- Reference: Arduino SAM-BA SAMD21 source in
  `~/.arduino15/.../samd/1.8.14/bootloaders/zero/`.

## 9. Open points (decisions.md)

- D3 wire protocol (unified custom vs standards), D4 trigger, D5 security,
  D6 wire image format.
- Device headers/CMSIS packs for SAMC21/L11, PIC32CK/CZ to confirm.
- Default transport per target + whether multi-transport probe at boot.

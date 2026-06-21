# Questions for Pierre

> I add open questions here instead of blocking. Pierre answers from time to time.
> I proceed with a sensible **default** meanwhile; an answer can change course later.
> Status: ❓ open · ✅ answered · 💤 proceeding-with-default
>
> Format per question: context, my default, and a space for the answer.

---

## Q1 — IP version tag in filenames: `V<ver>` vs Microchip `U<ver>`? ✅
You wrote `driver_xxxx_Vyyy.c`. Microchip's module codes are `Uxxxx` (e.g. SAMD21
SERCOM = `U2201`). I'm using `V2201` (your `V` + the numeric part).
**Default:** keep `driver_sercom_V2201.c` and document the mapping to `U2201`.
**Answer:** pour msch se sera U2201
**Resolution:** convention = `driver_<ip>_<vendorVer>.c` using the **real vendor IP
version code**. Microchip → `U<code>` (e.g. `driver_sercom_U2201.c`,
`driver_nvmctrl_U2207.c`). Other vendors keep their own scheme. Applied to
structure.md / methods.md / memory.

## Q2 — Bootloader region size budget per target? ❓
A generic multi-personality bootloader is **much larger than the 8 KB** Arduino reserves
on SAMD21. Options: (a) one personality per build → small; (b) several personalities
compiled-in → needs 16–32 KB reserved, shrinking app space.
**Default:** **one personality + one transport per build** (config-selected), keep the
region small; multi-personality runtime selection only where flash allows.
**Answer:**il y aura plusieurs option, il serait bien de documenter le cout de chaque option,example 
base 4kB,
+I2c 1KB,
+SAMBA 1kB,
...
 il peut etre prudent de prevoir des implementaiton peux couteuse en taille de code.
**Resolution:** ✅ Status → answered. Per-feature **code-size budget** documented in
`size-budget.md` (base + per-transport + per-personality, estimated now, measured with
`arm-none-eabi-size` later). Footprint is a first-class constraint → favor low-cost
implementations. See spec NFR1b.


## Q3 — One personality per binary, or several with runtime selection? ✅
Tied to Q2. Runtime auto-probe (try several transports/protocols) costs flash/RAM.
**Default:** compile-time single personality+transport now; design APIs so multi/runtime
is possible later without core changes.
**Answer:**yes autoprobe feature could be interestion, example support of usar on pin PA00/PA01 or PB00/PB01 or , ... and/or support of I2C on pin xxx or yyy
**Resolution:** ✅ Optional **autoprobe** added: config provides a list of
(transport, pin-mux) candidates; at boot the BL probes each and keeps the first active
one. API in `transport.h` (`transport_candidate_t`, `transport_autoprobe()`, optional
`probe()` per driver). Opt-in (size cost) — tracked in size-budget.md.

## Q4 — Exact STM32 and NXP products to target first? ✅
"≥1 product each" (directive #9). I need concrete parts for memory maps/headers.
**Default:** STM32 → **STM32F4 (e.g. F407)**; NXP → **Kinetis K64 (MK64F)**.
**Answer:**STM32F4 & Kinetis K64 (MK64F) ok
**Resolution:** ✅ Locked: ST = **STM32F407** (Cortex-M4, FPEC flash), NXP = **MK64F**
(Cortex-M4, FTFE flash). Driver dirs `src/stm32f4/`, `src/kinetis/` (already scaffolded).

## Q5 — Security level for v1? ✅
**Default:** integrity **CRC only** first (D5); image signing (MCUboot-style) later.
**Answer*** yex crc
**Resolution:** ✅ v1 = **CRC integrity only**. Signing/MCUboot later.

## Q6 — Wire image format on the link? ✅
**Default:** raw binary + explicit address/length framed with CRC; add Intel-HEX/UF2
parsing inside the relevant personalities.
**Answer:** according to standar protocol, we will do also our own apps, on this on address, size, data, crc, will be manages. and multi protocol at same time on multiple pins
**Resolution:** ✅ Support the **standard** protocols AND **our own** protocol (directive
#30): an **Intel-HEX-like** line format + extensions, managing address/size/data/CRC.
Multiple protocols run **simultaneously on multiple pins**. Our protocol = lib
`src/library/blhex/`; spec §4.5.

## Q7 — License posture given GPL references (Optiboot)? ✅
Optiboot is GPL; ST/NXP have their own SLAs. Our own code should stay clean-room.
**Default:** write original code; use extern/ only to learn the mechanics, never copy
GPL/SLA sources into ours. Pick a permissive license (MIT/Apache-2.0) for our code.
**Answer:** alsways respect licences, if we reuse something, our own code will be opensource with a licences, to not be engaged juridicaly, but keeping authors names, and location of original source code
**Resolution:** ✅ Always respect licenses. Our code is **open-source under our own
license** (permissive, e.g. Apache-2.0/MIT). When we learn from / adapt a reference,
**credit the original authors and cite the source location** in the file header. Don't
import incompatible (GPL/SLA) code into our tree. Add `LICENSE` + a `CREDITS.md`.

## Q8 — First implementation slice? ✅
Per directive #21 (one protocol / one MCU or one driver-type at a time).
**Default:** start with **SAMD21 driver layer** (nvmctrl flash + sercom UART + port),
then the **stk500** library, then the **arduino**/**stk600** apps.
**Answer:** start like this but at end on our bootloadaer app, wewill support by binary just 1 cpu at a time, but multiple protocol : I2C; usart;usb; .... en multiple optional pin, this will be define by aconfig.h file that can have a llist of protocol, and per protocol, a list of pin/ioset
**Resolution:** ✅ First slice = **ATSAMD20J18 / USART / arduino-like** (directive #29).
End state: **one CPU per binary**, but **many protocols on many optional pins**, driven
by a per-target **`config.h`** = list of protocols, and per protocol a list of pin/IO-set.

## Q9 — Raspberry Pi / SBCs (Zero,2,3,4,5) + competitors: host or target? 💤
Directive #31. RPi Zero/2/3/4/5 are Linux application-processor SBCs (not MCUs); a
"bootloader" there means U-Boot / the RPi firmware chain, a different domain.
**Default:** treat RPi + competitor SBCs (BeagleBone, Orange/Banana Pi, Radxa/Rock,
Odroid, Jetson) as **host platforms** for the uploader (arm32/arm64 Linux). Also add the
**RP2040 / RP2350 (Pico)** microcontrollers as bootloader **targets** (they fit the MCU
theme). Bare-metal/U-Boot bootloader *on the SBCs themselves* = out of scope unless you
say otherwise.
**Answer:** ok

---

## Toolchains to install (to unblock written / not-yet-covered ports)

Already present on this machine (no action): `arm-none-eabi-gcc` (13.2.1),
`avr-gcc` (7.3.0), `riscv64-unknown-elf-gcc`, host `gcc`/`clang`, `make`, `openocd`.

The ports below are **written but cannot build / cannot be added** only because the
cross toolchain is missing here. Installing these unblocks them:

| Toolchain | Install | Unblocks | Priority |
|---|---|---|---|
| **avr-gcc ≥ 12** (+ AVR-Dx_DFP atpack) | Microchip AVR GNU toolchain, or a newer distro `gcc-avr` | **AVR32DU32** link (objects already compile); modern AVR DA/DB/DD/EA/EB | high (closest to done) |
| **avr32-gcc** (Atmel AVR32 GNU, legacy) | Microchip legacy "AVR Toolchain (AVR32)" download | **AT32UC3** A0/A1/A4/B/C/L (AVR32 ISA) | medium |
| **MPLAB XC8** | Microchip XC8 installer (free tier) | **PIC18F46K50** + all **PIC18** xxK50; **PIC16** family | medium |
| **MPLAB XC16 / XC-DSC** | Microchip XC16 installer | **dsPIC33CH512MP508** + dsPIC33CH/CK 16-bit DSC | medium |
| **MPLAB XC32** (or `mips-mti-elf-gcc`) | Microchip XC32 installer | **PIC32MX / PIC32MZ EF / PIC32MK / PIC32MT** (MIPS32) — not yet started | low |
| **ESP-IDF** (+ `xtensa-esp32s3-elf-gcc`) | `git clone esp-idf && ./install.sh esp32s3` | **ESP32-S3** (written); ESP32 / ESP32-S2 (Xtensa LX6/7) | low |
| **msp430-gcc** (TI) | `apt install gcc-msp430` or TI download | MSP430 (TI 16-bit) — not yet started | optional |

Notes:
- Installing needs `sudo` (not passwordless here) and/or network + free disk — run them
  yourself, e.g. `! sudo bash scripts/setup_toolchains.sh` for the free GNU ones
  (arm/avr/riscv/openocd), then the Microchip/Espressif installers manually.
- **SAML11** (Cortex-M23) is NOT toolchain-blocked (arm-none-eabi works) — it needs a
  union-style CMSIS pack or hand-written flat-style drivers; tracked separately.
- After installing, wire the target into the build and run `make TARGET=<t>` +
  `make test`; see `toolchains.md` for the per-ISA matrix.
**Answer:**


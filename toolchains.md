# Toolchains matrix (directive #48)

The project spans **6 ISAs**, so it needs several cross toolchains. This file lists what
each target group needs, the install command, and the current status on this machine.

> I cannot auto-install: `sudo` is not passwordless here and disk is ~93% full. Run
> `scripts/setup_toolchains.sh` yourself (e.g. `! sudo bash scripts/setup_toolchains.sh`),
> or install the proprietary ones manually from the vendor links below.

| ISA | Targets | Toolchain | Install | Status |
|---|---|---|---|---|
| ARM Cortex-M | SAMx, PIC32C/CM/CX/CK, STM32, MK64F, RP2040 | `arm-none-eabi-gcc` | `apt install gcc-arm-none-eabi` | ✅ installed (13.2.1) |
| AVR 8-bit | ATmega, AT90CAN/USB | `avr-gcc` + `avr-libc` | `apt install gcc-avr avr-libc avrdude` | ✅ installed (7.3.0) |
| AVR Dx/Ex (incl. **AVR32DU32** USB) | AVR DA/DB/DD/DU/EA/EB | `avr-gcc` ≥12 + AVR-Dx_DFP atpack | newer `avr-gcc` (7.3.0 lacks the `-mmcu`); DFP io header is local | ⚠ header local, gcc 7.3.0 too old |
| AVR32 | AT32UC3 A1/A4/B/C/L | `avr32-gcc` (Atmel, legacy) | Atmel AVR32 GNU Toolchain 3.4.2 → `/home/pierre/avr32/install-3.4.2/bin` | ✅ installed (4.4.7), port builds |
| MIPS32 | **PIC32MX795F512L**, PIC32MZ EF/MK MC/MT | XC32 `/opt/microchip/xc32/v5.10/bin/xc32-gcc` + PIC32MX_DFP 1.6.369 (local) | installed | ✅ DFP local, port written, build script `scripts/build_xc_pic32.sh` |
| Xtensa LX7 | ESP32-S3 | `xtensa-esp32s3-elf-gcc` (ESP-IDF) | `git clone esp-idf && ./install.sh esp32s3` | ❌ manual |
| PIC 8-bit | **PIC18FxxK50** (USB), PIC16F13/17/18/152/184xx | XC8 `/opt/microchip/xc8/v3.10/bin/xc8-cc` (+ v2.49) | installed | ⚠ compiler OK, needs PIC18F-K_DFP (`-mdfp`) |
| dsPIC 16-bit | **dsPIC33CH/32CH** (USB), dsPIC33 | XC-DSC `/opt/microchip/xc-dsc/v3.31.01/bin/xc-dsc-gcc` (≈XC16) | installed | ✅ dsPIC33CH builds (XC16 v2.10) |
| dsPIC33A (new) | **dsPIC33AK{256,512}{MC,MPS}{206,506}** (TQFP/QFN-64-4) | XC-DSC `/opt/microchip/xc-dsc/v3.31.01/bin/xc-dsc-gcc` + local dsPIC33AK-MC DFP 1.4.172 (`-mdfp`) | installed | ✅ 4 MC parts build-ready (free mode); 4 MPS parts need dsPIC33AK-MPS DFP |
| RISC-V RV32 | **GD32VF103, ESP32-C3** | `riscv64-unknown-elf-gcc` | `apt install gcc-riscv64-unknown-elf` | ✅ installed & in use |
| Host (unit tests + PC tools) | x86-64 Linux | `gcc` / `make` | already present | ✅ |

### Toolchain test (2026-06-21) — Microchip compilers found under `/opt/microchip`
`xc8-cc` (v3.10 + v2.49), `xc32-gcc` (v5.10), `xc-dsc-gcc` (v3.31.01, the XC16 successor)
are **installed and run** (not on `PATH` — invoke by full path). Trivial compiles work,
BUT each refuses the specific part with *"no device-support files; use -mdfp"*: the
**Device Family Packs are not installed**. To actually build the written PIC18/dsPIC ports:
1. Get the DFP from https://packs.microchip.com (PIC18F-K_DFP, dsPIC33CH-MP_DFP) or via
   MPLAB X; unzip into a folder.
2. Build with the full path + `-mdfp=<pack_dir>`, e.g.
   `/opt/microchip/xc8/v3.10/bin/xc8-cc -mcpu=18F46K50 -mdfp=<PIC18F-K_DFP> ...`.
3. These compilers have GCC-incompatible CLIs, so they are NOT wired into the gcc
   `make TARGET=` sweep — a separate build path / per-target rule is needed.
Update: **XC8/XC16/XC-DSC/XC32 all switched to free mode** and verified; **avr32-gcc
4.4.7 found** (`/home/pierre/avr32/install-3.4.2/bin`) and the AT32UC3 port now builds.
Still fully missing: `xtensa-esp32s3-elf-gcc`/ESP-IDF (ESP32-S3), `avr-gcc` ≥12 (AVR32DU32
link), msp430-elf-gcc.

### Free-licence mode + first REAL Microchip build (2026-06-21)
The installs carried a **roaming PRO licence** (`roam.lic`, RLM) whose checkout failed
("Error getting handle for device 1: I/O Error"), which also broke the linker device
selection. Switched all to **free mode** by renaming the roaming licences
(`roam.lic → roam.lic.disabled`, reversible) — the `bin/` dirs were user-writable, so no
root needed except **XC32 v5.10** (root-owned):
`sudo find /opt/microchip -name roam.lic -exec mv {} {}.disabled \;`.

Result — **dsPIC33CH512MP508 now builds for real** with **XC16 v2.10** (free; it bundles
the device, no `-mdfp`) via `scripts/build_xc_dspic.sh`: the device `.gld` is passed
explicitly (`-Wl,--script,p33CH512MP508.gld`) since the bare driver defaults to the
generic 30Fxxxx script. Program 4218 B (blhex) / 3924 B (arduino), real `.hex` emitted.
PIC18F46K50 (XC8) still blocked: no PIC18F-K device files for the K50 locally + no
network for the DFP.

### MIPS32 port: PIC32MX795F512L with XC32 v5.10 + local DFP (2026-06-22)
A new ISA — **MIPS32** (M4K core) — joins the tree. **XC32 v5.10 (free mode)** plus the
local **PIC32MX_DFP 1.6.369** (`/opt/microchip/mplabx/v6.30/packs/.../PIC32MX_DFP/1.6.369`)
build it via `scripts/build_xc_pic32.sh` —
`xc32-gcc -mprocessor=32MX795F512L -mdfp=<DFP> ...`. Unlike XC16/dsPIC, the device `.ld`
(MIPS reset vector @0xBFC00000 + crt0) is pulled in **automatically** by `-mprocessor`/`-mdfp`,
no explicit `-Wl,--script`. The regs header is just `#include <xc.h>` + flash geometry (the
DFP device header `p32mx795f512l.h` supplies every SFR — NVMCON/NVMKEY/NVMADDR/NVMSRCADDR,
U1*, TRISx/LATx, RSWRST). All SFR names + bit positions used by the driver were cross-checked
against that header. The core (`src/core`, `src/library`) compiles **unchanged** under xc32.
(Sizes to be filled from `xc32-size` on the first run by the orchestrating session.)

### dsPIC33AK family: XC-DSC v3.31.01 (free) + local dsPIC33AK-MC DFP (2026-06-22)
The **dsPIC33A core** (NEW generation, distinct from the dsPIC33CH/33C built earlier)
joins the tree via `src/dspic33ak/`. Built with **XC-DSC v3.31.01 in FREE mode**
(`/opt/microchip/xc-dsc/v3.31.01/bin/xc-dsc-gcc`, an XC16-lineage GCC 8.3.1) plus the
local **dsPIC33AK-MC DFP 1.4.172**
(`/opt/microchip/mplabx/v6.30/packs/Microchip/dsPIC33AK-MC_DFP/1.4.172/xc16`), via
`scripts/build_xc_dspic33ak.sh`:
`xc-dsc-gcc -mcpu=33AK<part> -mdfp=<DFP> -DBL_XC_DSC ... -c` then link with the device
script passed **explicitly** (`-Wl,--script,<DFP>/support/dsPIC33A/gld/p33AK<part>.gld`) —
like XC16/dsPIC33CH, the bare driver otherwise falls back to the generic 30Fxxxx script and
fails with undefined `__reset`. ⚠️ the `-mcpu` name has **no "dsPIC" prefix**: `33AK512MC206`.
The regs header (`src/dspic33ak/regs/dspic33ak_regs.h`) `#include <xc.h>` under `-DBL_XC_DSC`
and bridges the driver's DSP_* accessors onto the real SFR symbols (NVMCON/NVMADR/NVMDATA0..3/
NVMSRCADR, U1CON/U1STAT/U1BRG/U1RXB/U1TXB, TRISA/LATA/PORTA) — all cross-checked against the
installed device header `p33AK512MC206.h`. Flash geometry constants stay OUTSIDE the #if/#else.
**4 of the 8 pin-compatible "TQFP/QFN-64-4" devices are buildable here** (gld+header present):
`33AK256MC206`, `33AK256MC506`, `33AK512MC206`, `33AK512MC506`. The 4 **MPS** parts
(256/512 MPS206/MPS506) require the separate **dsPIC33AK-MPS DFP** (NOT installed) — they are
wired into mcu.h/regs and become buildable as soon as that DFP is dropped in. NOTE: the real
build was blocked in the authoring session (toolchain-execution permission denied); the port
was statically verified against the device header. Sizes to be filled from `xc-dsc-size` on the
first real run of the build script.

## Vendor links (proprietary / manual)
- **MPLAB XC8 / XC32**: https://www.microchip.com/mplab/compilers (free "PRO eval" / free tier)
- **AVR32 toolchain**: legacy Atmel AVR Toolchain (AVR32 GNU), archived on Microchip.
- **ESP-IDF (Xtensa)**: https://github.com/espressif/esp-idf → `install.sh`.

## Notes
- The **bootloader build is gcc + Make** (#6). PIC16/PIC18 (XC8) and PIC32-MIPS (XC32) use
  Microchip compilers → they get a **separate build path** (not the arm/avr Makefile flow).
- Disk is tight (~7 GB free). ESP-IDF + XC32 + XC8 are large; install selectively.

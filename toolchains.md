# Toolchains matrix (directive #48)

The project spans **9 ISAs** (ARM Cortex-M, AVR 8-bit, AVR32, PIC 8-bit, PIC 16-bit,
MIPS32, RISC-V, Xtensa) across **9 toolchain suites**, so it needs several cross
toolchains. This file lists what each target group needs, the install command, and the
current status on this machine. **All 9 suites are now installed and used** (2026-07-03);
`docs/supported-mcus.md` = **177 buildable targets**. `./configure` and `cmake` both
autodetect the 9 suites (see `docs/autoconf-detect.md`, `docs/cmake-autodetect.md`).

> I cannot auto-install: `sudo` is not passwordless here and disk is ~93% full. Run
> `scripts/setup_toolchains.sh` yourself (e.g. `! sudo bash scripts/setup_toolchains.sh`),
> or install the proprietary ones manually from the vendor links below.

| ISA | Targets | Toolchain | Install | Status |
|---|---|---|---|---|
| ARM Cortex-M | SAMx, PIC32C/CM/CX/CK, STM32, MK64F, RP2040 | `arm-none-eabi-gcc` | `apt install gcc-arm-none-eabi` | ✅ installed (13.2.1) |
| AVR 8-bit | ATmega, AT90CAN/USB | `avr-gcc` + `avr-libc` | `apt install gcc-avr avr-libc avrdude` | ✅ installed (7.3.0) |
| AVR Dx/Ex (incl. **AVR32DU32** USB) | AVR DA/DB/DD/DU/EA/EB | `avr-gcc` ≥12 + AVR-Dx_DFP atpack | modern toolchain at `/home/pierre/avr8-gnu-toolchain-4.0.0.52-linux/avr8-gnu-toolchain-linux_x86_64/bin/avr-gcc` | ✅ **avr-gcc 15.1.0 found** (also 3.6.2.1778); used by 48p-1 group |
| AVR32 | AT32UC3 A1/A4/B/C/L | `avr32-gcc` (Atmel, legacy) | Atmel AVR32 GNU Toolchain 3.4.2 → `/home/pierre/avr32/install-3.4.2/bin` | ✅ installed (4.4.7), port builds |
| MIPS32 | **PIC32MX795F512L**, **PIC32MM GPM/GPL** (microMIPS), PIC32MZ EF/MK MC/MT | XC32 `/opt/microchip/xc32/v5.10/bin/xc32-gcc` + PIC32MX_DFP 1.6.369 / PIC32MM DFP (local) | installed | ✅ builds: PIC32MX (`build_xc_pic32.sh`) + PIC32MM 4956/4524 B (`build_xc_pic32mm.sh`) |
| Xtensa | ESP32, ESP32-S2, **ESP32-S3** | `xtensa-esp32s3-elf-gcc` (ESP-IDF) | `/home/pierre/.espressif/tools/xtensa-esp-elf/esp-15.2.0_20251204/xtensa-esp-elf/bin/` + esp-idf at `/home/pierre/esp/esp-idf` | ✅ **xtensa-esp32(-s2/-s3)-elf-gcc 15.2.0 found** |
| PIC 8-bit | **PIC18** K/Q + high-pin/legacy, **PIC16F1 big list (~65)** | XC8 `/opt/microchip/xc8/v3.10/bin/xc8-cc` (+ v2.49) | installed | ✅ PIC18F45K50 (`build_xc_pic18.sh`) + PIC16F1 ~65 parts (`build_xc_pic16.sh`) build |
| PIC 16-bit | **PIC24 F/H/E**, **dsPIC33CH/33F/33E/33CK** | XC16 `/opt/microchip/xc16/v2.10/bin/` / XC-DSC `/opt/microchip/xc-dsc/v3.31.01/bin/xc-dsc-gcc` | installed | ✅ PIC24 (`build_xc_pic24.sh`) + dsPIC33F/E/CK (`build_xc_dspic33{f,e,ck}.sh`) + 33CH (`build_xc_dspic.sh`) build |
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
link), msp430-elf-gcc. **(SUPERSEDED 2026-06-27/07-03: xtensa-esp 15.2.0 + ESP-IDF and
modern avr-gcc 15.1.0 are now installed and used — see the inventory below; only msp430
remains unused/no target.)**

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

---

## Full toolchain location inventory (verified 2026-06-27)

Absolute paths to every cross-compiler found on this machine. Most Microchip/vendor
toolchains are **NOT on `PATH`** — invoke by full path or via the per-target build script.

| Toolchain | Version | Absolute path | On PATH? |
|---|---|---|---|
| arm-none-eabi-gcc | 13.2.1 | `/usr/bin/arm-none-eabi-gcc` | ✅ yes |
| avr-gcc (classic) | 7.3.0 | `/usr/bin/avr-gcc` | ✅ yes |
| avr-gcc (modern) | **15.1.0** | `/home/pierre/avr8-gnu-toolchain-4.0.0.52-linux/avr8-gnu-toolchain-linux_x86_64/bin/avr-gcc` | ❌ full path |
| avr-gcc (modern alt) | (3.6.2.1778) | `/home/pierre/avr8-gnu-toolchain-3.6.2.1778-linux/.../bin/avr-gcc` | ❌ full path |
| avr32-gcc | **4.4.7** (AVR32 tc 3.4.2) | `/home/pierre/avr32/install-3.4.2/bin/avr32-gcc` | ❌ full path |
| riscv64-unknown-elf-gcc | (RV32 multilib) | `/usr/bin/riscv64-unknown-elf-gcc` | ✅ yes |
| xtensa-esp32-elf-gcc | **15.2.0** | `/home/pierre/.espressif/tools/xtensa-esp-elf/esp-15.2.0_20251204/xtensa-esp-elf/bin/xtensa-esp32-elf-gcc` | ❌ full path |
| xtensa-esp32s2-elf-gcc | **15.2.0** | `…/xtensa-esp-elf/bin/xtensa-esp32s2-elf-gcc` (same dir) | ❌ full path |
| xtensa-esp32s3-elf-gcc | **15.2.0** | `…/xtensa-esp-elf/bin/xtensa-esp32s3-elf-gcc` (same dir) | ❌ full path |
| ESP-IDF (framework) | — | `/home/pierre/esp/esp-idf` (tools under `/home/pierre/.espressif`) | n/a |
| XC8 | v3.10 (+ v2.49) | `/opt/microchip/xc8/v3.10/bin/xc8-cc` | ❌ full path |
| XC16 | v2.10 | `/opt/microchip/xc16/v2.10/bin/` | ❌ full path |
| XC-DSC (XC16 successor) | v3.31.01 (gcc 8.3.1) | `/opt/microchip/xc-dsc/v3.31.01/bin/xc-dsc-gcc` (+ v3.19) | ❌ full path |
| XC32 | **v5.10** | `/opt/microchip/xc32/v5.10/bin/xc32-gcc` | ❌ full path |
| MPLAB X | v6.30 | `/opt/microchip/mplabx/v6.30` | n/a |
| host gcc / clang | — | `/usr/bin/gcc`, `/usr/bin/clang` | ✅ yes |

**Newly unblocked 2026-06-27** (toolchain found → port can be finalized):
- **AVR32DU32** ← modern avr-gcc 15.1.0
- **AT32UC3A0512** ← avr32-gcc 4.4.7
- **ESP32-S3 / ESP32 / ESP32-S2** ← xtensa-esp32*-elf-gcc 15.2.0

**Still genuinely blocked:**
- **PIC32AK GC** (PIC32A core) — local XC32 **v5.10 rejects `-mprocessor=32AK…GC…`** ("CPU
  not recognized"); needs a newer XC32 with PIC32A support. DFP PIC32AK-GC 1.1.53 IS installed.
- **dsPIC33AK MPS** parts — need the **dsPIC33AK-MPS DFP** (not installed).
- **PIC18F46K50** — needs its own **PIC18F-K_DFP** entry (45K50 stands in for the family).

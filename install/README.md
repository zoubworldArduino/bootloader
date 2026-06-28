<!-- SPDX-License-Identifier: Apache-2.0 ; Copyright (c) 2026 zoubata <zoubata@yahoo.fr> -->
# install/ — toolchain gathering point

Single place that gathers **every compiler suite this project builds with**, as
**symlinks** (never copies — installers + installed trees are several GB). Regenerate
with `scripts/link_toolchains.sh` (idempotent). Everything here except this README is
**gitignored** (the targets are machine-specific, outside the repo).

Purpose: feed the planned **autoconf/automake/CMake toolchain autodetection** (probe
`./install/<name>/bin`) and document a **reproducible reinstall** from the installers.

## `installers/` — installer archives (VirtualBox share `/shared/`)
| Symlink | Suite | Installs / unblocks |
|---|---|---|
| `MPLABX-v6.30-linux-installer.tar` | MPLAB X 6.30 (+ DFP packs) | device packs for every Microchip part |
| `xc8-v3.10-…​.run`, `xc8-v2.49-…​.run` | XC8 | PIC10/12/16/18 |
| `xc32-v5.10-…​.run` | XC32 | PIC32 MIPS (MX/MZ/MK/MM) |
| `xc-dsc-v3.31.01-…​.run`, `xc-dsc-v3.19-…​.run` | XC-DSC | dsPIC33A |
| `arm-gnu-toolchain-6.3.1.508-…​.tar.gz` | GNU Arm bare-metal | all Cortex-M targets |
| `avr8-gnu-toolchain-4.0.0.52-…​.tar.gz` | avr-gcc 15.1 (modern) | megaAVR-0, AVR Dx/Ex, AVR32DU32 |
| `avr8-gnu-toolchain-3.6.2.1778-…​.tar.gz` | avr-gcc (older) | classic AVR 8-bit |
| `crosstool-source-v4.tar.gz` | crosstool-NG sources | building further GNU cross suites |

XC16 (dsPIC33CH/PIC24) is installed under `/opt/microchip/xc16` but its installer is
not in `/shared/`. avr32-gcc (AT32UC3) is built under `$HOME/avr32` (no installer here).

## installed suite roots (symlinks → real install dir)
`xc8 xc16 xc32 xc-dsc mplabx` → `/opt/microchip/...` · `arm-gnu`→`/opt/arm`,
`arm-gnu-home`→`$HOME/arm-gnu-toolchain-6.3.1.508` · `avr8`→`/opt/avr8`,
`avr8-15.1`/`avr8-3.6`→`$HOME` avr8 trees · `avr32`→`$HOME/avr32/install-3.4.2` ·
`xtensa-esp`→`$HOME/.espressif/.../xtensa-esp-elf`, `esp-idf`→`$HOME/esp/esp-idf` ·
`system-usr`→`/usr` (PATH `arm-none-eabi-*`, `avr-gcc`, `riscv64-unknown-elf-*`, `gcc`).

See `toolchains.md` for the authoritative per-ISA version/path inventory.

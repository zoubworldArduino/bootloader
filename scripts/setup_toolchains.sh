#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Install the freely-available cross toolchains needed by the bootloader.
# Run with sudo:  sudo bash scripts/setup_toolchains.sh
# Proprietary toolchains (XC8 for PIC16, XC32 for PIC32-MIPS, AVR32, ESP-IDF) are
# NOT installed here — see toolchains.md for vendor links.
set -e

APT_PKGS=(
  gcc-arm-none-eabi          # ARM Cortex-M (SAMx, PIC32C, STM32, NXP, RP2040)
  gcc-avr avr-libc avrdude   # AVR 8-bit (ATmega, AT90, AVR Dx/Ex)
  gcc-riscv64-unknown-elf    # RISC-V (optional/future)
  build-essential make       # host (unit tests + PC tools)
  openocd                    # flashing/debug
)

if command -v apt-get >/dev/null; then
  apt-get update
  apt-get install -y "${APT_PKGS[@]}" || true
else
  echo "No apt-get; install equivalents for your distro: ${APT_PKGS[*]}"
fi

echo
echo "Installed (gcc/avr/riscv/openocd). Still MANUAL (see toolchains.md):"
echo "  - MPLAB XC8   (PIC16/PIC18)"
echo "  - MPLAB XC32  (PIC32 MIPS: MX/MZ/MK/MT)"
echo "  - AVR32 GNU   (AT32UC3)"
echo "  - ESP-IDF     (Xtensa: ESP32-S3)"

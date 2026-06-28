#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# link_toolchains.sh — gather every compiler suite this project uses under ./install/
# as SYMLINKS (never copies — the installers + installed trees total several GB):
#   install/installers/<file>  -> the installer archive in the /shared VBox folder
#   install/<name>/            -> the already-installed suite root (/opt, $HOME, /usr)
# Idempotent. Machine-specific (targets live outside the repo) → install/* is gitignored;
# only this script and install/README.md are tracked. Feeds the planned autoconf/CMake
# toolchain autodetection (probe ./install/<name>/bin) and a reproducible reinstall.
set -u
cd "$(dirname "$0")/.."
INSTALL=install
mkdir -p "$INSTALL" "$INSTALL/installers"

link() { # <dest-name> <target-path>
  local dest=$1 tgt=$2
  if [ -e "$tgt" ]; then ln -sfn "$tgt" "$INSTALL/$dest"; printf '  ok   %-22s -> %s\n' "$dest" "$tgt"
  else printf '  MISS %-22s   (%s)\n' "$dest" "$tgt"; fi
}

echo "== installer archives (VBox share /shared) =="
if [ -d /shared ]; then
  for f in /shared/*.run /shared/*.tar.gz /shared/*.tar; do
    [ -e "$f" ] || continue
    case "$f" in *Radar*|*COIN*) continue;; esac   # unrelated payloads
    ln -sfn "$f" "$INSTALL/installers/$(basename "$f")"
    printf '  ok   installers/%s\n' "$(basename "$f")"
  done
else
  echo "  (/shared not mounted — installer archives unavailable)"
fi

echo "== installed suite roots =="
# Microchip free-mode XC + packs
link xc8          /opt/microchip/xc8/v3.10
link xc16         /opt/microchip/xc16/v2.10
link xc32         /opt/microchip/xc32/v5.10
link xc-dsc       /opt/microchip/xc-dsc/v3.31.01
link mplabx       /opt/microchip/mplabx/v6.30
# GNU ARM (bare-metal)
link arm-gnu      /opt/arm
link arm-gnu-home /home/pierre/arm-gnu-toolchain-6.3.1.508-linux.any.x86_64
# AVR 8-bit
link avr8         /opt/avr8
link avr8-15.1    /home/pierre/avr8-gnu-toolchain-4.0.0.52-linux/avr8-gnu-toolchain-linux_x86_64
link avr8-3.6     /home/pierre/avr8-gnu-toolchain-3.6.2.1778-linux
# AVR32 (AT32UC3)
link avr32        /home/pierre/avr32/install-3.4.2
# Xtensa / ESP
link xtensa-esp   /home/pierre/.espressif/tools/xtensa-esp-elf/esp-15.2.0_20251204/xtensa-esp-elf
link esp-idf      /home/pierre/esp/esp-idf
# system PATH suites (arm-none-eabi / avr / riscv64-unknown-elf / gcc)
link system-usr   /usr

echo "done — ./install/ gathers installers + installed suites (all symlinks)"

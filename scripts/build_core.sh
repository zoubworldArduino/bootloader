#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# build_core.sh <core> — build the blhex bootloader for EVERY MCU target whose
# CPU core matches <core>, each with the toolchain that core needs (most are on
# PATH; the megaAVR-0/AVR-Dx, AVR32 and Xtensa toolchains are invoked by absolute
# path, mirroring scripts/gen_supported_mcus.sh and toolchains.md).
#
# Recognised cores:
#   cortex-m0plus cortex-m23 cortex-m3 cortex-m4 cortex-m7 cortex-m33
#   avr            (classic 8-bit AVR / XMEGA — default avr-gcc)
#   avrxt          (megaAVR-0 + AVR Dx — avr-gcc 15.1.0)
#   avr32          (AT32UC3 — avr32-gcc 4.4.7)
#   riscv          (RV32 — riscv64-unknown-elf-gcc + esp32c3)
#   xtensa         (ESP32 / ESP32-S3 — xtensa-esp32*-elf-gcc)
#
# Microchip free-mode XC ports (PIC18/PIC16/dsPIC/PIC32-MIPS) are NOT here — they
# build through scripts/build_xc.sh (GCC-incompatible CLI). Prints PASS/FAIL + the
# real .text size per target; exit status = number of failures.
set -u
cd "$(dirname "$0")/.."

ALT_AVR=/home/pierre/avr8-gnu-toolchain-4.0.0.52-linux/avr8-gnu-toolchain-linux_x86_64/bin
AVR32=/home/pierre/avr32/install-3.4.2/bin
XTENSA=/home/pierre/.espressif/tools/xtensa-esp-elf/esp-15.2.0_20251204/xtensa-esp-elf/bin

# target name -> short core key
core_of() {
  case "$1" in
    atsamd20*|atsamd21*|atsamc21*|atsaml21*|atsaml22*|rp2040|pic32cm1216mc*|pic32cm6408pl*) echo cortex-m0plus;;
    atsaml11*|pic32cm5164ls*|pic32cm1216le*)                                                echo cortex-m23;;
    atsam3x*|stm32f1*|efm32*)                                                               echo cortex-m3;;
    atsame51*|atsame53*|atsame54*|stm32f4*|stm32g4*|mk64*|mk66*|nrf52840|ra4m1|tm4c123*|pic32cx*) echo cortex-m4;;
    samv71*)                                                                                echo cortex-m7;;
    pic32ck*|pic32cz*)                                                                       echo cortex-m33;;
    atmega809|atmega1609|atmega3209|atmega4809|avr*da*|avr*db*|avr32du*)                     echo avrxt;;
    at32uc3*)                                                                                echo avr32;;
    atmega*|at90*|atxmega*)                                                                  echo avr;;
    ch32v*|gd32v*|esp32c3)                                                                   echo riscv;;
    esp32|esp32s3)                                                                           echo xtensa;;
    *)                                                                                       echo other;;
  esac
}

# .text bytes of an elf, trying every size tool we may have
size_of() {
  local elf=$1 s v
  for s in arm-none-eabi-size riscv64-unknown-elf-size avr-size \
           "$ALT_AVR/avr-size" "$AVR32/avr32-size" \
           "$XTENSA/xtensa-esp32-elf-size" "$XTENSA/xtensa-esp32s3-elf-size"; do
    command -v "${s%% *}" >/dev/null 2>&1 || [ -x "${s%% *}" ] || continue
    v=$($s "$elf" 2>/dev/null | tail -1 | awk '{print $1}')
    [ -n "$v" ] && { echo "$v"; return; }
  done
  echo "?"
}

# build one target with its core's toolchain
build_one() {
  local t=$1 core=$2
  make TARGET="$t" APP=blhex clean >/dev/null 2>&1
  case "$core" in
    avrxt)  PATH="$ALT_AVR:$PATH" make TARGET="$t" APP=blhex >/dev/null 2>&1;;
    avr32)  PATH="$AVR32:$PATH"   make TARGET="$t" APP=blhex >/dev/null 2>&1;;
    xtensa) if [ "$t" = esp32s3 ]; then bash scripts/build_esp32s3.sh blhex >/dev/null 2>&1
            else make TARGET="$t" APP=blhex >/dev/null 2>&1; fi;;        # esp32 .mk embeds CROSS
    *)      make TARGET="$t" APP=blhex >/dev/null 2>&1;;                 # arm / riscv / classic avr
  esac
}

[ $# -eq 1 ] || { echo "usage: $0 <core>" >&2; exit 2; }
want=$1
fail=0 n=0
for mk in config/targets/*.mk; do
  t=$(basename "$mk" .mk)
  case "$t" in *common) continue;; esac
  [ "$(core_of "$t")" = "$want" ] || continue
  n=$((n+1))
  if build_one "$t" "$want"; then
    printf '  PASS  %-24s %6s B\n' "$t" "$(size_of "build/$t/bootloader_blhex.elf")"
  else
    printf '  FAIL  %-24s\n' "$t"; fail=$((fail+1))
  fi
done
[ "$n" -eq 0 ] && echo "  (no targets for core '$want')"
echo "  -- core $want: $((n-fail))/$n built, $fail failed"
exit "$fail"

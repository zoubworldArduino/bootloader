#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# REAL build of a dsPIC33F-family ("FJ", original dsPIC33F core) bootloader with
# Microchip XC16 v2.10 in FREE-licence mode. XC16 has a GCC-incompatible CLI + device
# linker scripts, so this dsPIC port is NOT in the gcc `make TARGET=` sweep; this is its
# dedicated build path (cf scripts/build_xc_dspic.sh for the 33CH master core).
#
#   - compiler: XC16 v2.10, free mode. v2.10 bundles every 33FJxxx device used here
#     (no -mdfp needed); the device linker script is passed explicitly (-Wl,--script)
#     because the bare driver otherwise falls back to the generic 30Fxxxx script.
#   - flash model: original dsPIC33F core has NO NVMADR registers — the NVM driver uses
#     TBLPAG + the TBLWT write latches (XC16 __builtin_tblwtl/h + __builtin_write_NVM).
#
# The FJ GP706 (general purpose) and MC706 (motor control) parts differ only by
# motor-control peripherals, not by the bootloader path; they share src/dspic33f.
#
# Usage: scripts/build_xc_dspic33f.sh [APP] [PART]
#        APP  = blhex | arduino     (default blhex)
#        PART = 33FJ64GP706 | 33FJ128GP706 | 33FJ64MC706 | 33FJ128MC706 | ...
#               (default 33FJ64GP706; must have a p<PART>.gld bundled in XC16)
set -e
cd "$(dirname "$0")/.."

XC16=/opt/microchip/xc16/v2.10/bin
CC=$XC16/xc16-gcc
BIN2HEX=$XC16/xc16-bin2hex
SIZE=$XC16/xc16-size
APP=${1:-blhex}
MCPU=${2:-33FJ64GP706}
GLD=/opt/microchip/xc16/v2.10/support/dsPIC33F/gld/p$MCPU.gld
OUT=build/dspic33f/$MCPU

if [ ! -f "$GLD" ]; then
  echo "ERROR: no device linker script for $MCPU ($GLD)"; exit 1
fi
mkdir -p "$OUT"

INC="-Isrc/include -Isrc/dspic33f/regs -Isrc/dspic33f/driver/nvm -Isrc/dspic33f/driver/uart \
     -Isrc/dspic33f/driver/gpio -Isrc/library/crc -Isrc/library/blhex -Isrc/library/hexparse \
     -Isrc/library/samba -Iconfig/targets/dspic33f"
# -D__dsPIC33F__ keys mcu.h's family branch; -D__dsPIC<PART>__ matches the explicit
# per-part list there (XC16 also auto-defines it from -mcpu, kept here for clarity).
CFLAGS="-mcpu=$MCPU -D__dsPIC33F__ -D__dsPIC${MCPU}__ -O1 -Wall $INC"

SRCS="src/dspic33f/startup_dspic33f.c src/dspic33f/hal_dspic33f.c \
      src/dspic33f/app_transport_dspic33f.c \
      src/dspic33f/driver/nvm/driver_nvm_dspic33f.c \
      src/dspic33f/driver/uart/driver_uart_dspic33f.c \
      src/dspic33f/driver/gpio/driver_gpio_dspic33f.c \
      src/core/bl_main.c src/core/transport.c src/core/bl_protocol.c \
      src/library/crc/crc.c"
case "$APP" in
  blhex)   SRCS="$SRCS src/app/blhex/blhex_app.c src/library/blhex/blhex.c src/library/hexparse/hexparse.c" ;;
  arduino) SRCS="$SRCS src/app/arduino/arduino_app.c src/library/samba/samba.c" ;;
  *) echo "Unknown APP '$APP'"; exit 1 ;;
esac

echo "[xc16] compiling $APP for $MCPU (free mode) ..."
OBJS=""
for f in $SRCS; do
  o="$OUT/$(echo "$f" | tr / _).o"
  $CC $CFLAGS -c "$f" -o "$o"
  OBJS="$OBJS $o"
done

echo "[xc16] linking with $(basename "$GLD") ..."
$CC -mcpu=$MCPU $OBJS -o "$OUT/bootloader_$APP.elf" -Wl,--script,"$GLD",--report-mem 2>&1 | grep -iE 'error|section|total|program|data' | head -20
$BIN2HEX "$OUT/bootloader_$APP.elf" >/dev/null 2>&1 || true
echo "[xc16] size:"; $SIZE "$OUT/bootloader_$APP.elf" 2>/dev/null | tail -2
echo "[xc16] done: $OUT/bootloader_$APP.elf (+ .hex)"

#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# REAL build of a dsPIC33E-family ("EP", enhanced dsPIC33E core) bootloader with
# Microchip XC16 v2.10 in FREE-licence mode. XC16 has a GCC-incompatible CLI + device
# linker scripts, so this dsPIC port is NOT in the gcc `make TARGET=` sweep; this is its
# dedicated build path (cf scripts/build_xc_dspic.sh).
#
#   - compiler: XC16 v2.10, free mode. v2.10 bundles every 33EPxxx device used here
#     (no -mdfp needed); the device linker script is passed explicitly (-Wl,--script).
#   - flash model: NVMADR/NVMADRU select the destination, row data is loaded into the
#     TBLWT write latches (XC16 __builtin_tblwtl/h + __builtin_write_NVM).
#
# Usage: scripts/build_xc_dspic33e.sh [APP] [PART]
#        APP  = blhex | arduino     (default blhex)
#        PART = 33EP256MU806 | 33EP512GP806 | 33EP256MC506 | 33EP512MC806 | ...
#               (default 33EP256MU806; must have a p<PART>.gld bundled in XC16)
set -e
cd "$(dirname "$0")/.."

XC16=/opt/microchip/xc16/v2.10/bin
CC=$XC16/xc16-gcc
BIN2HEX=$XC16/xc16-bin2hex
SIZE=$XC16/xc16-size
APP=${1:-blhex}
MCPU=${2:-33EP256MU806}
GLD=/opt/microchip/xc16/v2.10/support/dsPIC33E/gld/p$MCPU.gld
OUT=build/dspic33e/$MCPU

if [ ! -f "$GLD" ]; then
  echo "ERROR: no device linker script for $MCPU ($GLD)"; exit 1
fi
mkdir -p "$OUT"

INC="-Isrc/include -Isrc/dspic33e/regs -Isrc/dspic33e/driver/nvm -Isrc/dspic33e/driver/uart \
     -Isrc/dspic33e/driver/gpio -Isrc/library/crc -Isrc/library/blhex -Isrc/library/hexparse \
     -Isrc/library/samba -Iconfig/targets/dspic33e"
CFLAGS="-mcpu=$MCPU -D__dsPIC33E__ -D__dsPIC${MCPU}__ -O1 -Wall $INC"

SRCS="src/dspic33e/startup_dspic33e.c src/dspic33e/hal_dspic33e.c \
      src/dspic33e/app_transport_dspic33e.c \
      src/dspic33e/driver/nvm/driver_nvm_dspic33e.c \
      src/dspic33e/driver/uart/driver_uart_dspic33e.c \
      src/dspic33e/driver/gpio/driver_gpio_dspic33e.c \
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

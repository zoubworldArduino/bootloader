#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# REAL build of a dsPIC33CK-family (single-core dsPIC33C) bootloader with Microchip
# XC16 v2.10 in FREE-licence mode. XC16 has a GCC-incompatible CLI + device linker
# scripts, so this dsPIC port is NOT in the gcc `make TARGET=` sweep; this is its
# dedicated build path (cf scripts/build_xc_dspic.sh for the dual-core 33CH).
#
#   - compiler: XC16 v2.10, free mode. v2.10 bundles every 33CKxxx device used here
#     (no -mdfp needed); the device linker script (in the shared dsPIC33C/gld dir) is
#     passed explicitly (-Wl,--script).
#   - flash: FLAT NVMADR/NVMSRCADR model (same as 33CH master core); UART: the NEW
#     high-baud UART IP (UxMODE/UxSTAH FIFO), distinct from 33CH/33F/33E classic UART.
#
# Usage: scripts/build_xc_dspic33ck.sh [APP] [PART]
#        APP  = blhex | arduino     (default blhex)
#        PART = 33CK64MP105 | 33CK64MC105 | ...
#               (default 33CK64MP105; must have a p<PART>.gld bundled in XC16)
set -e
cd "$(dirname "$0")/.."

XC16=/opt/microchip/xc16/v2.10/bin
CC=$XC16/xc16-gcc
BIN2HEX=$XC16/xc16-bin2hex
SIZE=$XC16/xc16-size
APP=${1:-blhex}
MCPU=${2:-33CK64MP105}
GLD=/opt/microchip/xc16/v2.10/support/dsPIC33C/gld/p$MCPU.gld
OUT=build/dspic33ck/$MCPU

if [ ! -f "$GLD" ]; then
  echo "ERROR: no device linker script for $MCPU ($GLD)"; exit 1
fi
mkdir -p "$OUT"

INC="-Isrc/include -Isrc/dspic33ck/regs -Isrc/dspic33ck/driver/nvm -Isrc/dspic33ck/driver/uart \
     -Isrc/dspic33ck/driver/gpio -Isrc/library/crc -Isrc/library/blhex -Isrc/library/hexparse \
     -Isrc/library/samba -Iconfig/targets/dspic33ck"
CFLAGS="-mcpu=$MCPU -D__dsPIC33CK__ -D__dsPIC${MCPU}__ -O1 -Wall $INC"

SRCS="src/dspic33ck/startup_dspic33ck.c src/dspic33ck/hal_dspic33ck.c \
      src/dspic33ck/app_transport_dspic33ck.c \
      src/dspic33ck/driver/nvm/driver_nvm_dspic33ck.c \
      src/dspic33ck/driver/uart/driver_uart_dspic33ck.c \
      src/dspic33ck/driver/gpio/driver_gpio_dspic33ck.c \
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

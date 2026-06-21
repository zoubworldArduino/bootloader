#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Real build of the dsPIC33CH512MP508 bootloader (master core) with Microchip XC16.
# XC16 has a GCC-incompatible CLI + device linker scripts, so this dsPIC port is NOT
# in the gcc `make TARGET=` sweep; this is its dedicated build path.
#
#   - compiler: XC16 v2.10 in FREE-licence mode (roaming PRO licence disabled, see
#     toolchains.md). v2.10 bundles the 33CH512MP508 device (no -mdfp needed).
#   - the device linker script is passed explicitly (-Wl,--script,<gld>) because the
#     bare driver invocation otherwise falls back to the generic 30Fxxxx script.
# Usage: scripts/build_xc_dspic.sh [APP]   (APP = blhex | arduino, default blhex)
set -e
cd "$(dirname "$0")/.."

XC16=/opt/microchip/xc16/v2.10/bin
CC=$XC16/xc16-gcc
BIN2HEX=$XC16/xc16-bin2hex
SIZE=$XC16/xc16-size
MCPU=33CH512MP508
GLD=/opt/microchip/xc16/v2.10/support/dsPIC33C/gld/p$MCPU.gld
APP=${1:-blhex}
OUT=build/dspic33ch
mkdir -p "$OUT"

INC="-Isrc/include -Isrc/dspic/regs -Isrc/dspic/driver/nvm -Isrc/dspic/driver/uart \
     -Isrc/dspic/driver/gpio -Isrc/library/crc -Isrc/library/blhex -Isrc/library/hexparse \
     -Isrc/library/samba -Iconfig/targets/dspic33ch"
CFLAGS="-mcpu=$MCPU -D__dsPIC33CH__ -O1 -Wall $INC"

SRCS="src/dspic/startup_dspic33ch.c src/dspic/hal_dspic33ch.c \
      src/dspic/app_transport_dspic33ch.c \
      src/dspic/driver/nvm/driver_nvm_dspic33ch.c \
      src/dspic/driver/uart/driver_uart_dspic33ch.c \
      src/dspic/driver/gpio/driver_gpio_dspic33ch.c \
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

echo "[xc16] linking with $GLD ..."
$CC -mcpu=$MCPU $OBJS -o "$OUT/bootloader_$APP.elf" -Wl,--script,"$GLD",--report-mem 2>&1 | grep -iE 'error|section|total|program|data' | head -20
$BIN2HEX "$OUT/bootloader_$APP.elf" >/dev/null 2>&1 || true
echo "[xc16] size:"; $SIZE "$OUT/bootloader_$APP.elf" 2>/dev/null | tail -2
echo "[xc16] done: $OUT/bootloader_$APP.elf (+ .hex)"

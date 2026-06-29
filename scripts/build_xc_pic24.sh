#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Real build of a PIC24F / PIC24H / PIC24E (Microchip 16-bit) bootloader with XC16.
# XC16 has a GCC-incompatible CLI + device linker scripts, so this PIC24 port is NOT in
# the gcc `make TARGET=` sweep; this is its dedicated build path (mirrors the dsPIC one).
#
#   - compiler: XC16 v2.10 in FREE-licence mode. v2.10 bundles every PIC24F/H/E device
#     used here (no -mdfp needed); each part's linker script p<PART>.gld is bundled too.
#   - the device linker script is passed explicitly (-Wl,--script,<gld>) so the bare
#     driver invocation does not fall back to a generic script.
#
# PIC24 is the MCU sibling of dsPIC33 (same XC16, same 24-bit program word, same NVMCON
# + NVMKEY 0x55/0xAA unlock, same UART1 IP). All parts share the src/pic24 drivers/regs;
# the regs header switches per family (__PIC24F__/__PIC24H__/__PIC24E__) for the NVM
# geometry / NVMADR vs table-latch model / PORT block address. The bootloader region
# (config.h: BL_APP_BASE/BL_REGION_SIZE) is family-generic.
#
# Usage: scripts/build_xc_pic24.sh [APP] [PART]
#        APP  = blhex                     (default blhex)
#        PART = 24FJ64GA006 | 24FJ128GA006 | 24FJ256GA606 | 24FJ256GB206 |
#               24FJ256DA206 | 24FJ128GA202 | 24FJ512GA606 |
#               24HJ64GP206 | 24HJ128GP206 | 24HJ256GP206 |
#               24EP256GP206 | 24EP512GP806      (default 24FJ128GA006)
#               (the -mcpu suffix; must have a p<PART>.gld bundled in XC16)
set -e
cd "$(dirname "$0")/.."

XC16=/opt/microchip/xc16/v2.10/bin
CC=$XC16/xc16-gcc
BIN2HEX=$XC16/xc16-bin2hex
SIZE=$XC16/xc16-size
APP=${1:-blhex}
PART=${2:-24FJ128GA006}

# Auto-select the DFP/support family that carries this part from its prefix.
case "$PART" in
  24F*) FAM=PIC24F; FAMDEF=__PIC24F__ ;;
  24H*) FAM=PIC24H; FAMDEF=__PIC24H__ ;;
  24E*) FAM=PIC24E; FAMDEF=__PIC24E__ ;;
  *) echo "ERROR: unknown PIC24 part prefix '$PART' (expect 24F*/24H*/24E*)"; exit 1 ;;
esac
GLD=/opt/microchip/xc16/v2.10/support/$FAM/gld/p$PART.gld
PARTDEF=__PIC$PART__                          # e.g. __PIC24FJ128GA006__
LPART=$(echo "pic$PART" | tr 'A-Z' 'a-z')     # config dir, e.g. pic24fj128ga006
CFGDIR=config/targets/$LPART
OUT=build/pic24/$PART

if [ ! -f "$GLD" ]; then
  echo "ERROR: no device linker script for $PART ($GLD)"; exit 1
fi
if [ ! -f "$CFGDIR/config.h" ]; then
  echo "ERROR: no config for $PART ($CFGDIR/config.h)"; exit 1
fi
mkdir -p "$OUT"

INC="-Isrc/include -Isrc/pic24/regs -Isrc/pic24/driver/nvm -Isrc/pic24/driver/uart \
     -Isrc/pic24/driver/gpio -Isrc/library/crc -Isrc/library/blhex -Isrc/library/hexparse \
     -Isrc/library/samba -I$CFGDIR"
# -D$FAMDEF keys the family branch in pic24_regs.h; -D$PARTDEF matches the explicit
# per-part list in mcu.h (XC16 auto-defines both from -mcpu, kept here for clarity).
CFLAGS="-mcpu=$PART -D$FAMDEF -D$PARTDEF -O1 -Wall $INC"

SRCS="src/pic24/startup_pic24.c src/pic24/hal_pic24.c \
      src/pic24/app_transport_pic24.c \
      src/pic24/driver/nvm/driver_nvm_pic24.c \
      src/pic24/driver/uart/driver_uart_pic24.c \
      src/pic24/driver/gpio/driver_gpio_pic24.c \
      src/core/bl_main.c src/core/transport.c src/core/bl_protocol.c \
      src/library/crc/crc.c"
case "$APP" in
  blhex)   SRCS="$SRCS src/app/blhex/blhex_app.c src/library/blhex/blhex.c src/library/hexparse/hexparse.c" ;;
  arduino) SRCS="$SRCS src/app/arduino/arduino_app.c src/library/samba/samba.c" ;;
  *) echo "Unknown APP '$APP'"; exit 1 ;;
esac

echo "[xc16] compiling $APP for $PART ($FAM, free mode) ..."
OBJS=""
for f in $SRCS; do
  o="$OUT/$(echo "$f" | tr / _).o"
  $CC $CFLAGS -c "$f" -o "$o"
  OBJS="$OBJS $o"
done

echo "[xc16] linking with $GLD ..."
$CC -mcpu=$PART $OBJS -o "$OUT/bootloader_$APP.elf" -Wl,--script,"$GLD",--report-mem 2>&1 | grep -iE 'error|section|total|program|data' | head -20
$BIN2HEX "$OUT/bootloader_$APP.elf" >/dev/null 2>&1 || true
echo "[xc16] size:"; $SIZE "$OUT/bootloader_$APP.elf" 2>/dev/null | tail -2
echo "[xc16] done: $OUT/bootloader_$APP.elf (+ .hex)"

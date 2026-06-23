#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# REAL build of the dsPIC33AK-family bootloader (dsPIC33A core, NEW generation) with
# Microchip XC-DSC v3.31.01 in FREE mode + a local DFP. Two dsPIC33AK pin-compatible
# groups, same dsPIC33A core / drivers, distinguished only by pin count:
#   - "TQFP/QFN-64-4" (64-pin): dsPIC33AK{256,512}{MC,MPS}{206,506}
#   - "48p-2"        (48-pin): dsPIC33AK{256,512}{MC,MPS}{205,505}
# Single-core. The device passed as $2 selects which gld/header is used.
#
# XC-DSC has a GCC-incompatible CLI (Microchip flow), so this port is NOT in the gcc
# `make TARGET=` sweep; this is its dedicated build path (cf scripts/build_xc_dspic.sh).
#
#   - compiler: xc-dsc-gcc (v3.31.01, free mode). The DFP supplies <xc.h> + the device
#     linker scripts; -mdfp points the compiler at it.
#   - the device .gld MUST be passed explicitly (-Wl,--script,<gld>) — otherwise the
#     linker falls back to the generic 30Fxxxx script and fails (undefined __reset).
#   - the -mcpu name has NO "dsPIC" prefix: e.g. 33AK512MC206 (not dsPIC33AK512MC206).
#
# Usage: scripts/build_xc_dspic33ak.sh [APP] [DEVICE]
#        APP    = blhex | arduino     (default blhex)
#        DEVICE = 64-pin: 33AK512MC206 | 33AK256MC206 | 33AK512MC506 | 33AK256MC506
#                 48-pin: 33AK512MC205 | 33AK256MC205 | 33AK512MC505 | 33AK256MC505
#                 (default 33AK512MC206 — must have a p33AK<DEVICE>.gld in the DFP;
#                  the MPS parts need the separate dsPIC33AK-MPS DFP, not installed)
set -e
cd "$(dirname "$0")/.."

XCDSC=/opt/microchip/xc-dsc/v3.31.01/bin
CC=$XCDSC/xc-dsc-gcc
BIN2HEX=$XCDSC/xc-dsc-bin2hex
SIZE=$XCDSC/xc-dsc-size
DFP=/opt/microchip/mplabx/v6.30/packs/Microchip/dsPIC33AK-MC_DFP/1.4.172/xc16

APP=${1:-blhex}
DEVICE=${2:-33AK512MC206}
GLD=$DFP/support/dsPIC33A/gld/p$DEVICE.gld
OUT=build/dspic33ak

if [ ! -f "$GLD" ]; then
  echo "ERROR: no device linker script for $DEVICE ($GLD)"; exit 1
fi
mkdir -p "$OUT"

INC="-Isrc/include -Isrc/dspic33ak/regs -Isrc/dspic33ak/driver/nvm \
     -Isrc/dspic33ak/driver/uart -Isrc/dspic33ak/driver/gpio \
     -Isrc/library/crc -Isrc/library/blhex -Isrc/library/hexparse -Isrc/library/samba \
     -Iconfig/targets/dspic33ak"
# BL_XC_DSC selects <xc.h> in dspic33ak_regs.h; -D__dsPIC33AK<dev>__ keys mcu.h + geometry.
CFLAGS="-mcpu=$DEVICE -mdfp=$DFP -DBL_XC_DSC -D__dsPIC$DEVICE__ -O1 -Wall $INC"

SRCS="src/dspic33ak/startup_dspic33ak.c src/dspic33ak/hal_dspic33ak.c \
      src/dspic33ak/app_transport_dspic33ak.c \
      src/dspic33ak/driver/nvm/driver_nvm_dspic33ak.c \
      src/dspic33ak/driver/uart/driver_uart_dspic33ak.c \
      src/dspic33ak/driver/gpio/driver_gpio_dspic33ak.c \
      src/core/bl_main.c src/core/transport.c src/core/bl_protocol.c \
      src/library/crc/crc.c"
case "$APP" in
  blhex)   SRCS="$SRCS src/app/blhex/blhex_app.c src/library/blhex/blhex.c src/library/hexparse/hexparse.c" ;;
  arduino) SRCS="$SRCS src/app/arduino/arduino_app.c src/library/samba/samba.c" ;;
  *) echo "Unknown APP '$APP'"; exit 1 ;;
esac

echo "[xc-dsc] compiling $APP for $DEVICE (free mode) ..."
OBJS=""
for f in $SRCS; do
  o="$OUT/$(echo "$f" | tr / _).o"
  $CC $CFLAGS -c "$f" -o "$o"
  OBJS="$OBJS $o"
done

echo "[xc-dsc] linking with $(basename "$GLD") ..."
$CC -mcpu=$DEVICE -mdfp=$DFP $OBJS -o "$OUT/bootloader_${APP}_$DEVICE.elf" \
    -Wl,--script,"$GLD",--report-mem 2>&1 | grep -iE 'error|section|total|program|data' | head -20
$BIN2HEX "$OUT/bootloader_${APP}_$DEVICE.elf" >/dev/null 2>&1 || true
echo "[xc-dsc] size:"; $SIZE "$OUT/bootloader_${APP}_$DEVICE.elf" 2>/dev/null | tail -2
echo "[xc-dsc] done: $OUT/bootloader_${APP}_$DEVICE.elf (+ .hex)"

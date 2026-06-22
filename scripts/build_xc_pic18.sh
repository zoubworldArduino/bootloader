#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Real build of the PIC18F45K50 (Microchip PIC18, 8-bit Harvard core) bootloader with
# Microchip XC8. XC8 has a Microchip device flow (-mcpu + -mdfp pulls the device's
# config/SFR headers and linker placement), so this PIC18 port is NOT in the gcc
# `make TARGET=` sweep; this is its dedicated build path (same pattern as
# scripts/build_xc_dspic.sh and scripts/build_xc_pic32.sh).
#
#   - compiler: XC8 v3.10 in FREE-licence mode (/opt/microchip/xc8/v3.10).
#   - device pack (DFP): PIC18F-K_DFP 1.15.303 (local). It contains the PIC18F45K50
#     (the 46K50 the port was first written against is NOT in this DFP, but the 45K50
#     is the same USB 8-bit family — identical EUSART, EECON/TBLPTR table engine and
#     I/O ports — so the existing src/pic18/ drivers compile unchanged for it).
#   - -DBL_XC8 makes src/pic18/regs/pic18f46k50_regs.h yield to <xc.h> (the DFP device
#     header supplies every SFR for -mcpu). XC8 also auto-defines __XC8, which lights up
#     the table-engine / RESET inline-asm intrinsics in the flash/hal drivers.
#   - XC8 compiles each .c to a .p1, then links them into a real Intel .hex in one
#     device-aware pass (no gcc --specs / explicit linker script needed).
#
# Usage: scripts/build_xc_pic18.sh [APP]   (APP = blhex | arduino, default blhex)
set -e
cd "$(dirname "$0")/.."

XC8=/opt/microchip/xc8/v3.10/bin
CC=$XC8/xc8-cc
MCPU=18F45K50
DFP=/opt/microchip/mplabx/v6.30/packs/Microchip/PIC18F-K_DFP/1.15.303/xc8
APP=${1:-blhex}
OUT=build/pic18f45k50
mkdir -p "$OUT"

INC="-Isrc/include -Isrc/pic18/regs -Isrc/pic18/driver/eusart -Isrc/pic18/driver/flash \
     -Isrc/pic18/driver/gpio -Isrc/library/crc -Isrc/library/blhex -Isrc/library/hexparse \
     -Isrc/library/samba -Iconfig/targets/pic18f45k50"
# -DBL_XC8: use <xc.h>; -D__PIC18F46K50__: route mcu.h to the shared PIC18 reg header.
CFLAGS="-mcpu=$MCPU -mdfp=$DFP -DBL_XC8 -D__PIC18F46K50__ -O2 $INC"

SRCS="src/pic18/startup_pic18.c src/pic18/hal_pic18.c \
      src/pic18/app_transport_pic18.c \
      src/pic18/driver/eusart/driver_eusart_pic18.c \
      src/pic18/driver/flash/driver_flash_pic18.c \
      src/pic18/driver/gpio/driver_gpio_pic18.c \
      src/core/bl_main.c src/core/transport.c src/core/bl_protocol.c \
      src/library/crc/crc.c"
case "$APP" in
  blhex)   SRCS="$SRCS src/app/blhex/blhex_app.c src/library/blhex/blhex.c src/library/hexparse/hexparse.c" ;;
  arduino) SRCS="$SRCS src/app/arduino/arduino_app.c src/library/samba/samba.c" ;;
  *) echo "Unknown APP '$APP'"; exit 1 ;;
esac

echo "[xc8] compiling $APP for $MCPU (free mode) ..."
OBJS=""
for f in $SRCS; do
  o="$OUT/$(echo "$f" | tr / _).p1"
  $CC $CFLAGS -c "$f" -o "$o"
  OBJS="$OBJS $o"
done

echo "[xc8] linking -> $OUT/bootloader_$APP.hex ..."
# XC8 links the .p1 set into a .hex and prints a Memory Summary (program/data usage).
$CC -mcpu=$MCPU -mdfp=$DFP $OBJS -o "$OUT/bootloader_$APP.hex"
echo "[xc8] done: $OUT/bootloader_$APP.hex"

#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Real build of a Microchip PIC16F1xxxx (enhanced mid-range, 8-bit, 14-bit program
# word) bootloader with Microchip XC8. XC8 has a Microchip device flow (-mcpu + -mdfp
# pulls the device's config/SFR headers and linker placement), so this PIC16 port is
# NOT in the gcc `make TARGET=` sweep; this is its dedicated build path (same pattern
# as scripts/build_xc_pic18.sh).
#
#   - compiler: XC8 v3.10 in FREE-licence mode (/opt/microchip/xc8/v3.10).
#   - device pack (DFP): PIC16F1xxxx_DFP 1.29.444 (local) — contains every part below.
#   - -DBL_XC8 makes src/pic16/regs/pic16f1_regs.h yield to <xc.h> (the DFP device
#     header supplies every SFR for -mcpu). XC8 also auto-defines __XC8, lighting up
#     the asm("reset") / asm("goto ...") intrinsics in hal_pic16.c.
#   - -D__PIC16F<part>__ routes mcu.h + the per-part UART-flag/PPS switch in the regs
#     header (the RC1IF/TX1IF PIR register and the TX1 PPS output code differ per part).
#   - XC8 compiles each .c to a .p1, then links them into a real Intel .hex in one
#     device-aware pass (no gcc --specs / explicit linker script needed).
#
# Usage: scripts/build_xc_pic16.sh [APP] [PART]
#   APP  = blhex | arduino           (default blhex)
#   PART = PIC16F18446 | PIC16F13145 | PIC16F17146 | PIC16F18176 | PIC16F15244
#          (default PIC16F18446)
set -e
cd "$(dirname "$0")/.."

XC8=/opt/microchip/xc8/v3.10/bin
CC=$XC8/xc8-cc
APP=${1:-blhex}
PART=${2:-PIC16F18446}

# Pick the DFP that actually carries this part: the 5-digit PIC16F1xxxx parts live in
# PIC16F1xxxx_DFP, the older 4-digit PIC16F1 / PIC12F1 parts in PIC12-16F1xxx_DFP.
PK=/opt/microchip/mplabx/v6.30/packs/Microchip
DFP_5=$PK/PIC16F1xxxx_DFP/1.29.444
DFP_4=$PK/PIC12-16F1xxx_DFP/1.8.254
if   [ -f "$DFP_5/edc/$PART.PIC" ]; then DFP=$DFP_5/xc8
elif [ -f "$DFP_4/edc/$PART.PIC" ]; then DFP=$DFP_4/xc8
else echo "no installed DFP carries $PART" >&2; exit 1; fi

# -mcpu takes the bare part number (no "PIC"); the config dir is the lower-case part.
MCPU=${PART#PIC}
LPART=$(echo "$PART" | tr 'A-Z' 'a-z')
OUT=build/$LPART
mkdir -p "$OUT"

INC="-Isrc/include -Isrc/pic16/regs -Isrc/pic16/driver/eusart -Isrc/pic16/driver/flash \
     -Isrc/pic16/driver/gpio -Isrc/library/crc -Isrc/library/blhex -Isrc/library/hexparse \
     -Isrc/library/samba -Iconfig/targets/$LPART"
# -DBL_XC8: use <xc.h>; -D__<PART>__: route mcu.h + per-part regs switch.
CFLAGS="-mcpu=$MCPU -mdfp=$DFP -DBL_XC8 -D__${PART}__ -O2 $INC"

SRCS="src/pic16/startup_pic16.c src/pic16/hal_pic16.c \
      src/pic16/app_transport_pic16.c \
      src/pic16/driver/eusart/driver_eusart_pic16.c \
      src/pic16/driver/flash/driver_flash_pic16.c \
      src/pic16/driver/gpio/driver_gpio_pic16.c \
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

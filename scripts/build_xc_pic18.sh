#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Real build of a Microchip PIC18 (8-bit Harvard core) bootloader with Microchip XC8.
# XC8 has a Microchip device flow (-mcpu + -mdfp pulls the device's config/SFR headers
# and linker placement), so the PIC18 ports are NOT in the gcc `make TARGET=` sweep;
# this is their dedicated build path (same pattern as build_xc_pic16.sh / _dspic.sh).
#
#   - compiler: XC8 v3.10 in FREE-licence mode (/opt/microchip/xc8/v3.10).
#   - device packs (DFP): the script auto-selects the pack that actually carries the
#     requested part — PIC18F-K_DFP (K50, K40, K42) vs PIC18F-Q_DFP (Q10, Q43).
#   - -DBL_XC8 makes the regs header defer to <xc.h> (the DFP device header supplies
#     every SFR for -mcpu). -D__<PART>__ routes src/include/mcu.h and the per-family
#     #if engine/serial select in src/pic18/regs/pic18_modern_regs.h. XC8 also
#     auto-defines __XC8, lighting up the TBLRD/TBLWT/RESET inline-asm intrinsics.
#   - XC8 compiles each .c to a .p1, then links them into a real Intel .hex in one
#     device-aware pass (no gcc --specs / explicit linker script needed).
#
# Usage: scripts/build_xc_pic18.sh [APP] [PART]
#   APP  = blhex | arduino                (default blhex)
#   PART = PIC18F45K50 (default, backward-compatible) | PIC18F{24,25,26,27}{K40,K42,Q10}
#          | PIC18F{25,26,27}Q43   (and the LF siblings)
set -e
cd "$(dirname "$0")/.."

XC8=/opt/microchip/xc8/v3.10/bin
CC=$XC8/xc8-cc
PACKROOT=/opt/microchip/mplabx/v6.30/packs/Microchip
KDFP=$PACKROOT/PIC18F-K_DFP/1.15.303
QDFP=$PACKROOT/PIC18F-Q_DFP/1.28.451
JDFP=$PACKROOT/PIC18F-J_DFP/1.9.170
FDFP=$PACKROOT/PIC18Fxxxx_DFP/1.7.171      # legacy 65xx/8xxx (2002-era cores)

APP=${1:-blhex}
PART=${2:-PIC18F45K50}
PART_UC=$(echo "$PART" | tr 'a-z' 'A-Z')
PART_LC=$(echo "$PART" | tr 'A-Z' 'a-z')
MCPU=${PART_UC#PIC}                      # PIC18F26Q43 -> 18F26Q43

# Auto-select the DFP that carries this part's .PIC.
if   [ -f "$KDFP/edc/$PART_UC.PIC" ]; then DFP="$KDFP/xc8"
elif [ -f "$QDFP/edc/$PART_UC.PIC" ]; then DFP="$QDFP/xc8"
elif [ -f "$JDFP/edc/$PART_UC.PIC" ]; then DFP="$JDFP/xc8"
elif [ -f "$FDFP/edc/$PART_UC.PIC" ]; then DFP="$FDFP/xc8"
else echo "No DFP carries $PART_UC (.PIC not in PIC18F-K/Q/J/Fxxxx DFP)"; exit 1; fi

# Part define for mcu.h. The classic 45K50/46K50 route through the 46K50 header.
case "$PART_UC" in
  PIC18F45K50|PIC18F46K50) CPU_DEF="-D__PIC18F46K50__" ;;
  *)                       CPU_DEF="-D__${PART_UC}__"  ;;
esac

CFGDIR=config/targets/$PART_LC
[ -d "$CFGDIR" ] || { echo "Missing $CFGDIR (config.h)"; exit 1; }
OUT=build/$PART_LC
mkdir -p "$OUT"

INC="-Isrc/include -Isrc/pic18/regs -Isrc/pic18/driver/eusart -Isrc/pic18/driver/flash \
     -Isrc/pic18/driver/gpio -Isrc/library/crc -Isrc/library/blhex -Isrc/library/hexparse \
     -Isrc/library/samba -I$CFGDIR"
CFLAGS="-mcpu=$MCPU -mdfp=$DFP -DBL_XC8 $CPU_DEF -O2 $INC"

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

echo "[xc8] compiling $APP for $MCPU (free mode, DFP=$(basename "$(dirname "$DFP")")) ..."
OBJS=""
for f in $SRCS; do
  o="$OUT/$(echo "$f" | tr / _).p1"
  $CC $CFLAGS -c "$f" -o "$o"
  OBJS="$OBJS $o"
done

echo "[xc8] linking -> $OUT/bootloader_$APP.hex ..."
$CC -mcpu=$MCPU -mdfp=$DFP $OBJS -o "$OUT/bootloader_$APP.hex"
echo "[xc8] done: $OUT/bootloader_$APP.hex"

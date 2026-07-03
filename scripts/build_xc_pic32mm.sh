#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Real build of a PIC32MM-family (MIPS32 microAptiv UC, microMIPS-only ISA) bootloader
# with Microchip XC32. XC32 has a gcc-like CLI but a Microchip device flow
# (-mprocessor + -mdfp pulls the device .ld automatically), so this port is NOT in the
# gcc `make TARGET=` sweep; this is its dedicated build path (mirrors build_xc_pic32mz.sh).
#
#   - compiler: XC32 v5.10 in FREE-licence mode (/opt/microchip/xc32/v5.10). The
#     microMIPS ISA is implied by the -mprocessor=32MM... target — no extra flag.
#   - device pack (DFP): PIC32MM-GPM-0XX or PIC32MM-GPL-0XX, supplies <xc.h>, the
#     device startup + linker script (crt0 + MIPS reset vector at boot flash 0xBFC00000).
#
# All PIC32MM siblings share the src/pic32mm drivers (NVMCON/NVMKEY flash, ROW 256 B /
# PAGE 2 KB + PPS UART1); only config.h and the DFP (GPM vs GPL) differ. The GPM/GPL
# family is auto-selected from the part number.
#
# Usage: scripts/build_xc_pic32mm.sh [APP] [PART]
#        APP  = blhex | arduino | usb-dfu            (default blhex)
#        PART = 32MM0256GPM064 | 32MM0064GPM064 | 32MM0128GPM048 |
#               32MM0064GPL036 | 32MM0032GPL028 ...  (default 32MM0256GPM064)
set -e
cd "$(dirname "$0")/.."

XC32=/opt/microchip/xc32/v5.10/bin
CC=$XC32/xc32-gcc
BIN2HEX=$XC32/xc32-bin2hex
SIZE=$XC32/xc32-size
PACKS=/opt/microchip/mplabx/v6.30/packs/Microchip
APP=${1:-blhex}
MPROC=${2:-32MM0256GPM064}

# GPM and GPL are two DFPs; select from the part's family letter.
case "$MPROC" in
  32MM*GPM*) DFP=$PACKS/PIC32MM-GPM-0XX_DFP/1.5.160 ;;
  32MM*GPL*) DFP=$PACKS/PIC32MM-GPL-0XX_DFP/1.5.173 ;;
  *) echo "Unknown PART '$MPROC' (expected 32MM*GPM*|32MM*GPL*)"; exit 1 ;;
esac
TGT=$(echo "pic$MPROC" | tr 'A-Z' 'a-z')     # config dir, e.g. pic32mm0256gpm064
CFGDIR=config/targets/$TGT
OUT=build/pic32mm/$MPROC

if [ ! -d "$DFP" ]; then echo "ERROR: no DFP for $MPROC ($DFP)"; exit 1; fi
if [ ! -f "$CFGDIR/config.h" ]; then echo "ERROR: no config for $MPROC ($CFGDIR/config.h)"; exit 1; fi
mkdir -p "$OUT"

INC="-Isrc/include -Isrc/pic32mm/regs -Isrc/pic32mm/driver/nvm -Isrc/pic32mm/driver/uart \
     -Isrc/pic32mm/driver/gpio -Isrc/pic32mm/driver/usb -Isrc/library/crc -Isrc/library/blhex \
     -Isrc/library/hexparse -Isrc/library/samba -Isrc/library/usb -I$CFGDIR"
CFLAGS="-mprocessor=$MPROC -mdfp=$DFP -D__PIC32MM__ -O1 -Wall $INC"

SRCS="src/pic32mm/startup_pic32mm.c src/pic32mm/hal_pic32mm.c \
      src/pic32mm/app_transport_pic32mm.c \
      src/pic32mm/driver/nvm/driver_nvm_pic32mm.c \
      src/pic32mm/driver/uart/driver_uart_pic32mm.c \
      src/pic32mm/driver/gpio/driver_gpio_pic32mm.c \
      src/core/bl_main.c src/core/transport.c src/core/bl_protocol.c \
      src/library/crc/crc.c"
case "$APP" in
  blhex)   SRCS="$SRCS src/app/blhex/blhex_app.c src/library/blhex/blhex.c src/library/hexparse/hexparse.c" ;;
  arduino) SRCS="$SRCS src/app/arduino/arduino_app.c src/library/samba/samba.c" ;;
  usb-dfu) SRCS="$SRCS src/app/usb_dfu/usb_dfu_app.c src/library/usb/usb_device.c \
                 src/library/usb/dfu.c src/pic32mm/driver/usb/driver_usb_pic32mm.c" ;;
  *) echo "Unknown APP '$APP'"; exit 1 ;;
esac

echo "[xc32] compiling $APP for $MPROC (microMIPS, free mode) ..."
OBJS=""
for f in $SRCS; do
  o="$OUT/$(echo "$f" | tr / _).o"
  $CC $CFLAGS -c "$f" -o "$o"
  OBJS="$OBJS $o"
done

echo "[xc32] linking ..."
$CC -mprocessor=$MPROC -mdfp=$DFP $OBJS -o "$OUT/bootloader_$APP.elf"
$BIN2HEX "$OUT/bootloader_$APP.elf" >/dev/null 2>&1 || true
echo "[xc32] size:"; $SIZE "$OUT/bootloader_$APP.elf" 2>/dev/null
echo "[xc32] done: $OUT/bootloader_$APP.elf (+ .hex)"

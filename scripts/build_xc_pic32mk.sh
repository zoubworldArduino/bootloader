#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Real build of a PIC32MK-family (MIPS32 microAptiv / M-class core) bootloader with
# Microchip XC32. XC32 has a gcc-like CLI but a Microchip device flow (-mprocessor +
# -mdfp pulls the device .ld automatically), so this MIPS32 port is NOT in the gcc
# `make TARGET=` sweep; this is its dedicated build path (same pattern as
# scripts/build_xc_pic32.sh).
#
#   - compiler: XC32 v5.10 in FREE-licence mode (/opt/microchip/xc32/v5.10).
#   - device pack (DFP): supplies <xc.h>, the device startup + linker script.
#   - the device .ld (crt0 + MIPS reset vector at boot flash 0xBFC00000) is chosen
#     automatically by -mprocessor/-mdfp; no explicit -Wl,--script needed.
#
# The PIC32MK siblings share the src/pic32mk drivers (NVMCON/NVMKEY flash + PPS UART1)
# and the same 1 MB @0x9D000000 / ROW 512 B / PAGE 4 KB geometry (pic32mk_regs.h); only
# config.h and the DFP differ. Supported PARTs:
#   32MK1024MCF064  PIC32MK-MC (motor-control, default)
#   32MK1024GPK064  PIC32MK-GP (general-purpose)
#
# Usage: scripts/build_xc_pic32mk.sh [APP] [PART]
#        APP  = blhex | arduino                 (default blhex)
#        PART = 32MK1024MCF064 | 32MK1024GPK064 (default MC)
set -e
cd "$(dirname "$0")/.."

XC32=/opt/microchip/xc32/v5.10/bin
CC=$XC32/xc32-gcc
BIN2HEX=$XC32/xc32-bin2hex
SIZE=$XC32/xc32-size
PACKS=/opt/microchip/mplabx/v6.30/packs/Microchip
APP=${1:-blhex}
MPROC=${2:-32MK1024MCF064}

case "$MPROC" in
  32MK1024MCF064) DFP=$PACKS/PIC32MK-MC_DFP/1.12.263; TGT=pic32mk1024mcf064 ;;
  32MK1024GPK064) DFP=$PACKS/PIC32MK-GP_DFP/1.9.258;  TGT=pic32mk1024gpk064 ;;
  *) echo "Unknown PART '$MPROC' (expected 32MK1024MCF064|32MK1024GPK064)"; exit 1 ;;
esac
OUT=build/$TGT
mkdir -p "$OUT"

INC="-Isrc/include -Isrc/pic32mk/regs -Isrc/pic32mk/driver/nvm -Isrc/pic32mk/driver/uart \
     -Isrc/pic32mk/driver/gpio -Isrc/library/crc -Isrc/library/blhex -Isrc/library/hexparse \
     -Isrc/library/samba -Iconfig/targets/$TGT"
CFLAGS="-mprocessor=$MPROC -mdfp=$DFP -D__PIC32MK__ -O1 -Wall $INC"

SRCS="src/pic32mk/startup_pic32mk.c src/pic32mk/hal_pic32mk.c \
      src/pic32mk/app_transport_pic32mk.c \
      src/pic32mk/driver/nvm/driver_nvm_pic32mk.c \
      src/pic32mk/driver/uart/driver_uart_pic32mk.c \
      src/pic32mk/driver/gpio/driver_gpio_pic32mk.c \
      src/core/bl_main.c src/core/transport.c src/core/bl_protocol.c \
      src/library/crc/crc.c"
case "$APP" in
  blhex)   SRCS="$SRCS src/app/blhex/blhex_app.c src/library/blhex/blhex.c src/library/hexparse/hexparse.c" ;;
  arduino) SRCS="$SRCS src/app/arduino/arduino_app.c src/library/samba/samba.c" ;;
  *) echo "Unknown APP '$APP'"; exit 1 ;;
esac

echo "[xc32] compiling $APP for $MPROC (free mode) ..."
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

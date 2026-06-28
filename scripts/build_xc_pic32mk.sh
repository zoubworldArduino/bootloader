#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Real build of the PIC32MK1024MCF064 (MIPS32 microAptiv / M-class, motor-control)
# bootloader with Microchip XC32. XC32 has a gcc-like CLI but a Microchip device flow
# (-mprocessor + -mdfp pulls the device .ld automatically), so this MIPS32 port is NOT
# in the gcc `make TARGET=` sweep; this is its dedicated build path (same pattern as
# scripts/build_xc_pic32.sh).
#
#   - compiler: XC32 v5.10 in FREE-licence mode (/opt/microchip/xc32/v5.10).
#   - device pack (DFP): supplies <xc.h>, the p32MK1024MCF064 startup + linker script.
#   - the device .ld (crt0 + MIPS reset vector at boot flash 0xBFC00000) is chosen
#     automatically by -mprocessor/-mdfp; no explicit -Wl,--script needed.
# Usage: scripts/build_xc_pic32mk.sh [APP]   (APP = blhex | arduino, default blhex)
set -e
cd "$(dirname "$0")/.."

XC32=/opt/microchip/xc32/v5.10/bin
CC=$XC32/xc32-gcc
BIN2HEX=$XC32/xc32-bin2hex
SIZE=$XC32/xc32-size
MPROC=32MK1024MCF064
DFP=/opt/microchip/mplabx/v6.30/packs/Microchip/PIC32MK-MC_DFP/1.12.263
APP=${1:-blhex}
OUT=build/pic32mk1024mcf064
mkdir -p "$OUT"

INC="-Isrc/include -Isrc/pic32mk/regs -Isrc/pic32mk/driver/nvm -Isrc/pic32mk/driver/uart \
     -Isrc/pic32mk/driver/gpio -Isrc/library/crc -Isrc/library/blhex -Isrc/library/hexparse \
     -Isrc/library/samba -Iconfig/targets/pic32mk1024mcf064"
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

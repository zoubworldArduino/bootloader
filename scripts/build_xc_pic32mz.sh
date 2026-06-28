#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Real build of the PIC32MZ2048EFH100 (MIPS32 microAptiv / M-class core) bootloader
# with Microchip XC32. XC32 has a gcc-like CLI but a Microchip device flow
# (-mprocessor + -mdfp pulls the device .ld automatically), so this MIPS32 port is NOT
# in the gcc `make TARGET=` sweep; this is its dedicated build path (same pattern as
# scripts/build_xc_pic32.sh).
#
#   - compiler: XC32 v5.10 in FREE-licence mode (/opt/microchip/xc32/v5.10).
#   - device pack (DFP): supplies <xc.h>, the p32MZ2048EFH100 startup + linker script.
#   - the device .ld (crt0 + MIPS reset vector at boot flash 0xBFC00000) is chosen
#     automatically by -mprocessor/-mdfp; no explicit -Wl,--script needed.
# Usage: scripts/build_xc_pic32mz.sh [APP]   (APP = blhex | arduino, default blhex)
set -e
cd "$(dirname "$0")/.."

XC32=/opt/microchip/xc32/v5.10/bin
CC=$XC32/xc32-gcc
BIN2HEX=$XC32/xc32-bin2hex
SIZE=$XC32/xc32-size
MPROC=32MZ2048EFH100
DFP=/opt/microchip/mplabx/v6.30/packs/Microchip/PIC32MZ-EF_DFP/1.5.173
APP=${1:-blhex}
OUT=build/pic32mz2048efh100
mkdir -p "$OUT"

INC="-Isrc/include -Isrc/pic32mz/regs -Isrc/pic32mz/driver/nvm -Isrc/pic32mz/driver/uart \
     -Isrc/pic32mz/driver/gpio -Isrc/library/crc -Isrc/library/blhex -Isrc/library/hexparse \
     -Isrc/library/samba -Iconfig/targets/pic32mz2048efh100"
CFLAGS="-mprocessor=$MPROC -mdfp=$DFP -D__PIC32MZ__ -O1 -Wall $INC"

SRCS="src/pic32mz/startup_pic32mz.c src/pic32mz/hal_pic32mz.c \
      src/pic32mz/app_transport_pic32mz.c \
      src/pic32mz/driver/nvm/driver_nvm_pic32mz.c \
      src/pic32mz/driver/uart/driver_uart_pic32mz.c \
      src/pic32mz/driver/gpio/driver_gpio_pic32mz.c \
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

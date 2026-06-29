#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Real build of the PIC32MX795F512L (MIPS32 M4K core) bootloader with Microchip XC32.
# XC32 has a gcc-like CLI but a Microchip device flow (-mprocessor + -mdfp pulls the
# device .ld automatically), so this MIPS32 port is NOT in the gcc `make TARGET=` sweep;
# this is its dedicated build path (same pattern as scripts/build_xc_dspic.sh).
#
#   - compiler: XC32 v5.10 in FREE-licence mode (/opt/microchip/xc32/v5.10).
#   - device pack (DFP): supplies <xc.h>, the p32MX795F512L startup + linker script.
#   - the device .ld (crt0 + MIPS reset vector at boot flash 0xBFC00000) is chosen
#     automatically by -mprocessor/-mdfp; no explicit -Wl,--script needed.
# Usage: scripts/build_xc_pic32.sh [APP] [PART]
#   APP  = blhex | arduino                       (default blhex)
#   PART = XC32 -mprocessor name, e.g. 32MX150F128B (default 32MX795F512L)
# All PIC32MX 1xx/2xx/3xx…/7xx parts share the single PIC32MX_DFP and the same
# MIPS32 M4K core/NVMCON/UART IP, so the only per-part inputs are: the -mprocessor
# value (selects the device <xc.h> + .ld automatically) and a per-part config.h dir
# under config/targets/<name>. The lowercase config/build name is derived from PART:
#   32MX795F512L -> pic32mx795 (legacy default), else 32MXnnn… -> pic32mxnnn… .
set -e
cd "$(dirname "$0")/.."

XC32=/opt/microchip/xc32/v5.10/bin
CC=$XC32/xc32-gcc
BIN2HEX=$XC32/xc32-bin2hex
SIZE=$XC32/xc32-size
DFP=/opt/microchip/mplabx/v6.30/packs/Microchip/PIC32MX_DFP/1.6.369
APP=${1:-blhex}
MPROC=${2:-32MX795F512L}

# Derive the lowercase per-part config/build directory name from the -mprocessor.
if [ "$MPROC" = "32MX795F512L" ]; then
  NAME=pic32mx795                                  # legacy dir name (backward-compat)
else
  NAME="pic32mx$(printf '%s' "${MPROC#32MX}" | tr 'A-Z' 'a-z')"
fi
CFGDIR="config/targets/$NAME"
OUT="build/$NAME"
if [ ! -f "$CFGDIR/config.h" ]; then
  echo "ERROR: missing $CFGDIR/config.h for part $MPROC"; exit 1
fi
mkdir -p "$OUT"

INC="-Isrc/include -Isrc/pic32mx/regs -Isrc/pic32mx/driver/nvm -Isrc/pic32mx/driver/uart \
     -Isrc/pic32mx/driver/gpio -Isrc/library/crc -Isrc/library/blhex -Isrc/library/hexparse \
     -Isrc/library/samba -I$CFGDIR"
CFLAGS="-mprocessor=$MPROC -mdfp=$DFP -D__PIC32MX__ -O1 -Wall $INC"

SRCS="src/pic32mx/startup_pic32mx.c src/pic32mx/hal_pic32mx.c \
      src/pic32mx/app_transport_pic32mx.c \
      src/pic32mx/driver/nvm/driver_nvm_pic32mx.c \
      src/pic32mx/driver/uart/driver_uart_pic32mx.c \
      src/pic32mx/driver/gpio/driver_gpio_pic32mx.c \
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

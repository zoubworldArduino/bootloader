#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Real build of the AT32UC3A0512 bootloader (AVR32 UC3A — the project's 4th ISA, a
# 32-bit big-endian RISC, not ARM and not 8-bit AVR) with the Atmel AVR32 GNU Toolchain.
# avr32-gcc has a GCC-ish CLI but selects the device with -mpart=uc3a0512 (which pulls
# the bundled crt0 + device linker script: EVBA/.reset @ flash 0x80000000, SRAM @ 0x0),
# so this AVR32 port is NOT in the gcc `make TARGET=` sweep; this is its dedicated build
# path (same precedent as scripts/build_xc_pic32.sh / build_xc_dspic.sh).
#
#   - compiler: Atmel AVR32 GNU Toolchain 3.4.2 (avr32-gcc 4.4.7) at
#     /home/pierre/avr32/install-3.4.2/bin (override with AVR32_BIN=...).
#   - no AVR32 ASF/device headers on this machine, so the port uses the hand-written,
#     datasheet-checked src/at32uc3/uc3_regs.h (no <avr32/io.h>).
#   - -std=gnu99: avr32-gcc 4.4.7 predates C11 (no -std=gnu11).
#   - device linker script + crt0 are selected automatically by -mpart; no -Wl,--script.
# Usage: scripts/build_avr32.sh [APP]   (APP = blhex | arduino, default blhex)
set -e
cd "$(dirname "$0")/.."

AVR32_BIN=${AVR32_BIN:-/home/pierre/avr32/install-3.4.2/bin}
CC=$AVR32_BIN/avr32-gcc
OBJCOPY=$AVR32_BIN/avr32-objcopy
SIZE=$AVR32_BIN/avr32-size
MPART=uc3a0512
APP=${1:-blhex}
OUT=build/at32uc3a0512
mkdir -p "$OUT"

INC="-Isrc/include -Isrc/at32uc3 -Iconfig/targets/at32uc3a0512 \
     -Isrc/at32uc3/driver/usart -Isrc/at32uc3/driver/flashc -Isrc/at32uc3/driver/gpio \
     -Isrc/library/crc -Isrc/library/blhex -Isrc/library/hexparse -Isrc/library/samba"
# Same flags as the Makefile flow (gc-sections dead-code elimination) so the .text
# figure matches docs/supported-mcus.md.
CFLAGS="-mpart=$MPART -std=gnu99 -Os -Wall -Wextra -ffunction-sections -fdata-sections -fno-common $INC"

SRCS="src/at32uc3/startup_uc3.c src/at32uc3/hal_uc3.c \
      src/at32uc3/app_transport_uc3.c \
      src/at32uc3/driver/usart/driver_usart_uc3.c \
      src/at32uc3/driver/flashc/driver_flashc_uc3.c \
      src/at32uc3/driver/gpio/driver_gpio_uc3.c \
      src/core/bl_main.c src/core/transport.c src/core/bl_protocol.c \
      src/library/crc/crc.c"
case "$APP" in
  blhex)   SRCS="$SRCS src/app/blhex/blhex_app.c src/library/blhex/blhex.c src/library/hexparse/hexparse.c" ;;
  arduino) SRCS="$SRCS src/app/arduino/arduino_app.c src/library/samba/samba.c" ;;
  *) echo "Unknown APP '$APP'"; exit 1 ;;
esac

echo "[avr32] compiling $APP for $MPART (avr32-gcc 4.4.7) ..."
OBJS=""
for f in $SRCS; do
  o="$OUT/$(echo "$f" | tr / _).o"
  $CC $CFLAGS -c "$f" -o "$o"
  OBJS="$OBJS $o"
done

echo "[avr32] linking (crt0 + $MPART device script) ..."
$CC -mpart=$MPART -Wl,--gc-sections -Wl,-Map="$OUT/bootloader_$APP.map" $OBJS -o "$OUT/bootloader_$APP.elf"
$OBJCOPY -O ihex "$OUT/bootloader_$APP.elf" "$OUT/bootloader_$APP.hex"
echo "[avr32] size:"; $SIZE "$OUT/bootloader_$APP.elf"
echo "[avr32] done: $OUT/bootloader_$APP.elf (+ .hex)"

#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Real build of the ESP32-S3 bootloader (Espressif, Xtensa LX7 dual-core — the
# project's FIRST Xtensa ISA, 7th ISA instance overall, not ARM/RISC-V/AVR) with
# the Espressif Xtensa GNU toolchain (xtensa-esp32s3-elf-gcc 15.2.0).
#
# Xtensa is NOT in the normal `make TARGET=` gcc sweep (that sweep is for the
# arm/riscv ports); the S3 needs the xtensa triple + -mlongcalls, so this is its
# dedicated build path — same precedent as scripts/build_avr32.sh (AVR32 UC3) and
# the scripts/build_xc_*.sh ports.
#
#   - compiler: Espressif xtensa-esp32s3-elf-gcc 15.2.0 at
#     /home/pierre/.espressif/tools/xtensa-esp-elf/esp-15.2.0_20251204/xtensa-esp-elf/bin
#     (override with XTENSA_BIN=...). The core is selected by the toolchain's
#     bundled xtensa-config (esp32s3), NOT by a -march flag.
#   - -mlongcalls: IRAM/flash calls can exceed the Xtensa call range, so callx is
#     synthesised via a literal (required for this memory map).
#   - -mtext-section-literals: keep literal pools in .text so the single-section
#     IRAM placement in src/linker/esp32s3_bootzone.ld resolves them.
#   - bare-metal: -nostartfiles -nostdlib + our own _start (startup_esp32s3.S),
#     leaning on the ROM-installed VECBASE (no standalone vector table) exactly as
#     the written port intends. The shared src/core + src/library compile UNCHANGED.
#   - flash SPI-NOR erase/write ROM path is behind -DBL_ESP32S3_HAVE_ROM_FLASH
#     (needs esp-idf's esp32s3.rom.ld); OFF here, so erase/write are honest stubs.
# Usage: scripts/build_esp32s3.sh [APP]   (APP = blhex | arduino, default blhex)
set -e
cd "$(dirname "$0")/.."

XTENSA_BIN=${XTENSA_BIN:-/home/pierre/.espressif/tools/xtensa-esp-elf/esp-15.2.0_20251204/xtensa-esp-elf/bin}
CC=$XTENSA_BIN/xtensa-esp32s3-elf-gcc
OBJCOPY=$XTENSA_BIN/xtensa-esp32s3-elf-objcopy
SIZE=$XTENSA_BIN/xtensa-esp32s3-elf-size
LINKER=src/linker/esp32s3_bootzone.ld
APP=${1:-blhex}
OUT=build/esp32s3
mkdir -p "$OUT"

INC="-Isrc/include -Isrc/esp32s3/soc -Iconfig/targets/esp32s3 \
     -Isrc/esp32s3/driver/uart -Isrc/esp32s3/driver/spiflash \
     -Isrc/library/crc -Isrc/library/blhex -Isrc/library/hexparse -Isrc/library/samba"
# Same -Os + gc-sections flow as the Makefile sweep so the .text figure is
# comparable to docs/supported-mcus.md.
CFLAGS="-mlongcalls -mtext-section-literals -D__ESP32S3__ -std=gnu11 -Os \
        -Wall -Wextra -ffunction-sections -fdata-sections -fno-common $INC"

SRCS="src/esp32s3/startup_esp32s3.S src/esp32s3/hal_esp32s3.c \
      src/esp32s3/app_transport_esp32s3.c \
      src/esp32s3/driver/uart/driver_uart_esp32s3.c \
      src/esp32s3/driver/spiflash/driver_spiflash_esp32s3.c \
      src/core/bl_main.c src/core/transport.c src/core/bl_protocol.c \
      src/library/crc/crc.c"
case "$APP" in
  blhex)   SRCS="$SRCS src/app/blhex/blhex_app.c src/library/blhex/blhex.c src/library/hexparse/hexparse.c" ;;
  arduino) SRCS="$SRCS src/app/arduino/arduino_app.c src/library/samba/samba.c" ;;
  *) echo "Unknown APP '$APP'"; exit 1 ;;
esac

echo "[esp32s3] compiling $APP (xtensa-esp32s3-elf-gcc 15.2.0, Xtensa LX7) ..."
OBJS=""
for f in $SRCS; do
  o="$OUT/$(echo "$f" | tr / _).o"
  $CC $CFLAGS -c "$f" -o "$o"
  OBJS="$OBJS $o"
done

echo "[esp32s3] linking (our _start + $LINKER, ROM VECBASE, -nostdlib) ..."
$CC -mlongcalls -nostartfiles -nostdlib -T"$LINKER" \
    -Wl,--gc-sections -Wl,-Map="$OUT/bootloader_$APP.map" \
    $OBJS -lgcc -o "$OUT/bootloader_$APP.elf"
$OBJCOPY -O ihex   "$OUT/bootloader_$APP.elf" "$OUT/bootloader_$APP.hex"
$OBJCOPY -O binary "$OUT/bootloader_$APP.elf" "$OUT/bootloader_$APP.bin"
echo "[esp32s3] size:"; $SIZE "$OUT/bootloader_$APP.elf"
echo "[esp32s3] done: $OUT/bootloader_$APP.elf (+ .hex/.bin)"

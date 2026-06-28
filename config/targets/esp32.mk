# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Per-target build — ESP32 (original, Espressif, Xtensa LX6 DUAL-CORE). The
# project's FIRST Espressif Xtensa LX6 part (the S3 is LX7); 2nd Xtensa instance.
# EXTERNAL XIP SPI flash; the bootloader runs from internal SRAM, like the
# ESP32-S3 / ESP32-C3.
#
# REAL build on this machine with the Espressif Xtensa GNU toolchain
# (xtensa-esp32-elf-gcc 15.2.0), invoked by ABSOLUTE path (NOT on PATH). The core
# is selected by the toolchain's bundled xtensa-config (esp32), not a -march flag.
# Bare-metal: -nostdlib, our own _start (startup_esp32.S), leaning on the ROM
# VECBASE. -lgcc supplies the Xtensa integer-helper millicode (the bare runtime
# has no libc). Structure mirrors esp32s3.mk, but with the Xtensa esp32 triple.
#
# SPI-NOR erase/write ROM path is behind -DBL_ESP32_HAVE_ROM_FLASH (needs esp-idf's
# esp32.rom.ld for the esp_rom_spiflash_* symbols); OFF here, so erase/write are
# honest stubs (read is real via the XIP window).
CROSS      := /home/pierre/.espressif/tools/xtensa-esp-elf/esp-15.2.0_20251204/xtensa-esp-elf/bin/xtensa-esp32-elf-
MCPU       := -mlongcalls -mtext-section-literals
# (Xtensa selects the core via the toolchain's xtensa-config, not a -march flag;
#  -mlongcalls is required because IRAM/flash calls can exceed the call range.)
CPU_DEF    := -D__ESP32__
LINKER     := src/linker/esp32_bootzone.ld
SPECS      :=
LDEXTRA    := -T$(LINKER) -nostartfiles -nostdlib -lgcc
TARGET_INC := -Isrc/esp32/soc -Iconfig/targets/esp32 \
  -Isrc/esp32/driver/uart -Isrc/esp32/driver/spiflash
PORT_SRCS := \
  src/esp32/startup_esp32.S \
  src/esp32/hal_esp32.c \
  src/esp32/app_transport_esp32.c \
  src/esp32/driver/uart/driver_uart_esp32.c \
  src/esp32/driver/spiflash/driver_spiflash_esp32.c
APP ?= blhex
ifeq ($(APP),blhex)
  APP_SRCS := src/app/blhex/blhex_app.c src/library/blhex/blhex.c src/library/hexparse/hexparse.c
  TARGET_INC += -Isrc/library/blhex -Isrc/library/hexparse
else ifeq ($(APP),arduino)
  APP_SRCS := src/app/arduino/arduino_app.c src/library/samba/samba.c
else
  $(error Unknown APP '$(APP)')
endif
TARGET_SRCS := $(PORT_SRCS) $(APP_SRCS)

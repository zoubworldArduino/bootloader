# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Per-target build — ESP32-S3 (Espressif, Xtensa LX7 DUAL-CORE, USB). 7th ISA
# instance (1st Xtensa) / 3rd Espressif part. EXTERNAL XIP SPI flash; the
# bootloader runs from internal SRAM, like the ESP32-C3.
#
# ⚠️ NOT BUILDABLE ON THIS MACHINE: the Xtensa toolchain
#    (xtensa-esp32s3-elf-gcc) and ESP-IDF are ABSENT. This target is therefore
#    WRITTEN but NEITHER compiled NOR linked here — same status as at32uc3a0512.mk
#    (avr32-gcc absent). It is deliberately NOT wired into the standard build
#    sweep. To build/verify: install the Espressif Xtensa GNU toolchain + ESP-IDF
#    (esp-idf rom .ld provides the ROM SPIFlash symbols), then `make TARGET=esp32s3`.
#
# Structure mirrors esp32c3.mk (bare-metal, -nostdlib, our own _start), but with
# the Xtensa target triple and -mcpu=esp32s3 instead of -march=rv32imc.
CROSS      := xtensa-esp32s3-elf-
MCPU       := -mlongcalls -mtext-section-literals
# (Xtensa selects the core via the toolchain's xtensa-config, not a -march flag;
#  -mlongcalls is required because IRAM/flash calls can exceed the call range.)
CPU_DEF    := -D__ESP32S3__
LINKER     := src/linker/esp32s3_bootzone.ld
SPECS      :=
LDEXTRA    := -T$(LINKER) -nostartfiles -nostdlib
TARGET_INC := -Isrc/esp32s3/soc -Iconfig/targets/esp32s3 \
  -Isrc/esp32s3/driver/uart -Isrc/esp32s3/driver/spiflash
PORT_SRCS := \
  src/esp32s3/startup_esp32s3.S \
  src/esp32s3/hal_esp32s3.c \
  src/esp32s3/app_transport_esp32s3.c \
  src/esp32s3/driver/uart/driver_uart_esp32s3.c \
  src/esp32s3/driver/spiflash/driver_spiflash_esp32s3.c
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

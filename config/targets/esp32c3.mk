# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Per-target build — ESP32-C3 (Espressif, RISC-V RV32IMC single-core). 6th ISA
# instance / 2nd RISC-V vendor. EXTERNAL XIP SPI flash (the bootloader runs from
# internal SRAM). riscv64-unknown-elf-gcc (rv32 multilib), bare-metal: -nostdlib,
# our own _start. Models config/targets/gd32vf103.mk (no SPECS, LDEXTRA for -nostdlib).
CROSS      := riscv64-unknown-elf-
MCPU       := -march=rv32imc -mabi=ilp32
CPU_DEF    := -D__ESP32C3__
LINKER     := src/linker/esp32c3_bootzone.ld
SPECS      :=
LDEXTRA    := -T$(LINKER) -nostartfiles -nostdlib
TARGET_INC := -Isrc/esp32c3/soc -Iconfig/targets/esp32c3 \
  -Isrc/esp32c3/driver/uart -Isrc/esp32c3/driver/spiflash
PORT_SRCS := \
  src/esp32c3/startup_esp32c3.S \
  src/esp32c3/hal_esp32c3.c \
  src/esp32c3/app_transport_esp32c3.c \
  src/esp32c3/driver/uart/driver_uart_esp32c3.c \
  src/esp32c3/driver/spiflash/driver_spiflash_esp32c3.c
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

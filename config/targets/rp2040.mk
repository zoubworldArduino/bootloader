# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Per-target build — RP2040 (Raspberry Pi Pico, dual Cortex-M0+; one core used).
# 6th MCU family / new vendor (Raspberry Pi). Particulars: EXTERNAL QSPI flash run
# in place (XIP @ 0x10000000), a 256-byte boot2 stage at the flash origin, and
# self-programming through the on-chip bootrom flash functions. Uses cmsis/core
# (Cortex-M0+) like the SAMD20 port; device regs are a minimal hand-written header
# (src/rp2040/regs/rp2040_regs.h) since the Pico SDK was not present.
CROSS      := arm-none-eabi-
MCPU       := -mcpu=cortex-m0plus -mthumb
CPU_DEF    := -D__RP2040__
LINKER     := src/linker/rp2040_bootzone.ld
CMSIS_CORE := cmsis/core
TARGET_INC := -Isrc/rp2040/regs -Iconfig/targets/rp2040 \
  -Isrc/rp2040/driver/uart -Isrc/rp2040/driver/flash
PORT_SRCS := \
  src/rp2040/startup_rp2040.c \
  src/rp2040/boot2_rp2040.c \
  src/rp2040/hal_rp2040.c \
  src/rp2040/app_transport_rp2040.c \
  src/rp2040/driver/uart/driver_uart_pl011.c \
  src/rp2040/driver/flash/driver_flash_rp2040.c
APP ?= blhex
ifeq ($(APP),blhex)
  APP_SRCS := src/app/blhex/blhex_app.c src/library/blhex/blhex.c src/library/hexparse/hexparse.c
  TARGET_INC += -Isrc/library/blhex -Isrc/library/hexparse
else ifeq ($(APP),arduino)
  APP_SRCS := src/app/arduino/arduino_app.c src/library/samba/samba.c
else
  $(error Unknown APP '$(APP)' — use blhex or arduino)
endif
TARGET_SRCS := $(PORT_SRCS) $(APP_SRCS)

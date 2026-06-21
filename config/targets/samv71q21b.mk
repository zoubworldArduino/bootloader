# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Per-target build — SAMV71Q21B (Microchip/Atmel). Cortex-M7 (ARMv7E-M), the highest
# Cortex-M tier (after M0+/M3/M4/M4F already ported). Single EEFC flash @ 0x00400000,
# SAM-style dedicated UART/PIO/PMC. Reuses the SAM3X M3/M4 startup verbatim (ARMv7-M
# vector table + VTOR), the Cortex-M7 core comes from cmsis/core5 (core_cm7.h).
# FPU left in soft-float for the bootloader (no FP state to stack); caches/TCM stay
# disabled at reset, so no cache maintenance is needed.

CROSS      := arm-none-eabi-
MCPU       := -mcpu=cortex-m7 -mthumb
CPU_DEF    := -D__SAMV71Q21B__
LINKER     := src/linker/samv71q21b_bootzone.ld
CMSIS_CORE := cmsis/core5

TARGET_INC := \
  -Isrc/samv71/cmsis \
  -Iconfig/targets/samv71q21b \
  -Isrc/samv71/driver/uart \
  -Isrc/samv71/driver/eefc

PORT_SRCS := \
  src/sam3x/startup_sam3x.c \
  src/samv71/hal_samv71.c \
  src/samv71/app_transport_samv71.c \
  src/samv71/driver/uart/driver_uart_samv71.c \
  src/samv71/driver/eefc/driver_eefc_samv71.c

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

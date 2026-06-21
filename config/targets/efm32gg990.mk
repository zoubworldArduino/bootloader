# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Per-target build — EFM32GG990F1024 (Silicon Labs / Energy Micro "Giant Gecko").
# Cortex-M3, NEW ARM VENDOR (Silicon Labs joins Atmel/Microchip, ST, NXP, Nordic):
# MSC flash, USART-class UART0. Reuses the M3 startup (src/sam3x/startup_sam3x.c)
# and the hand-written register header (src/efm32gg/regs/efm32gg_regs.h).
CROSS      := arm-none-eabi-
MCPU       := -mcpu=cortex-m3 -mthumb
CPU_DEF    := -D__EFM32GG990F1024__
LINKER     := src/linker/efm32gg990_bootzone.ld
CMSIS_CORE := cmsis/core

TARGET_INC := \
  -Isrc/efm32gg/regs \
  -Iconfig/targets/efm32gg990 \
  -Isrc/efm32gg/driver/usart \
  -Isrc/efm32gg/driver/flash

PORT_SRCS := \
  src/sam3x/startup_sam3x.c \
  src/efm32gg/hal_efm32gg.c \
  src/efm32gg/app_transport_efm32gg.c \
  src/efm32gg/driver/usart/driver_usart_efm32gg.c \
  src/efm32gg/driver/flash/driver_flash_efm32gg.c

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

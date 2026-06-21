# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Per-target build — nRF52840 (Nordic Semiconductor, Cortex-M4F). New ARM VENDOR
# (5th: after Atmel/Microchip, ST, NXP, Raspberry Pi). Particulars: 1 MB internal
# flash @0x00000000 programmed through the very simple NVMC (word write / page
# erase), and the legacy polled UART0 (NRF_UART0) instead of the UARTE/DMA block.
# Uses cmsis/core5 (Cortex-M4) and a minimal hand-written device header
# (src/nrf52840/regs/nrf52840_regs.h) since the Nordic MDK was not present.
CROSS      := arm-none-eabi-
MCPU       := -mcpu=cortex-m4 -mthumb
CPU_DEF    := -D__NRF52840__
LINKER     := src/linker/nrf52840_bootzone.ld
CMSIS_CORE := cmsis/core5
TARGET_INC := -Isrc/nrf52840/regs -Iconfig/targets/nrf52840 \
  -Isrc/nrf52840/driver/uart -Isrc/nrf52840/driver/flash
PORT_SRCS := \
  src/nrf52840/startup_nrf52840.c \
  src/nrf52840/hal_nrf52840.c \
  src/nrf52840/app_transport_nrf52840.c \
  src/nrf52840/driver/uart/driver_uart_nrf52840.c \
  src/nrf52840/driver/flash/driver_flash_nrf52840.c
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

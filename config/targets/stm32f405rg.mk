# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Per-target build — STM32F405RG (Cortex-M4, STMicroelectronics). Different VENDOR:
# proves the architecture spans ARM vendors beyond Atmel/Microchip. Reuses the M3/M4
# startup (src/sam3x/startup_sam3x.c).
CROSS      := arm-none-eabi-
MCPU       := -mcpu=cortex-m4 -mthumb
CPU_DEF    := -DSTM32F405xx
LINKER     := src/linker/stm32f405_bootzone.ld
CMSIS_CORE := cmsis/core5
TARGET_INC := -Isrc/stm32f4/cmsis -Iconfig/targets/stm32f405rg \
  -Isrc/stm32f4/driver/usart -Isrc/stm32f4/driver/flash
PORT_SRCS := \
  src/sam3x/startup_sam3x.c \
  src/stm32f4/hal_stm32f4.c \
  src/stm32f4/app_transport_stm32f4.c \
  src/stm32f4/driver/usart/driver_usart_stm32f4.c \
  src/stm32f4/driver/flash/driver_flash_stm32f4.c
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

# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Per-target build — STM32G431 (Nucleo-G431, Cortex-M4F, STMicroelectronics).
# 3rd ST family (after STM32F405/F4 and STM32F103/F1): same vendor, M4F core, but a
# THIRD distinct flash IP — the G4 FPEC erases by 2 KB page selected via FLASH->CR.PNB
# and programs by double-word (64-bit), vs the F4 sector/word and the F1 page/half-word
# FPEC. Reuses the M3/M4 startup (startup_sam3x.c) and the Cortex-M4 CMSIS core (core5).
# Built soft-float (-mcpu=cortex-m4, no -mfpu): the polled bootloader needs no FPU.
CROSS      := arm-none-eabi-
MCPU       := -mcpu=cortex-m4 -mthumb
CPU_DEF    := -D__STM32G431__ -DSTM32G431xx
LINKER     := src/linker/stm32g431_bootzone.ld
CMSIS_CORE := cmsis/core5
TARGET_INC := -Isrc/stm32g4/regs -Iconfig/targets/stm32g431 \
  -Isrc/stm32g4/driver/usart -Isrc/stm32g4/driver/flash
PORT_SRCS := \
  src/sam3x/startup_sam3x.c \
  src/stm32g4/hal_stm32g4.c \
  src/stm32g4/app_transport_stm32g4.c \
  src/stm32g4/driver/usart/driver_usart_stm32g4.c \
  src/stm32g4/driver/flash/driver_flash_stm32g4.c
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

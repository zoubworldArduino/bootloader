# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Per-target build — STM32F103C8 ("blue pill", Cortex-M3, STMicroelectronics).
# 2nd ST family (after STM32F405/F4): same vendor, different core (M3 vs M4) and a
# different flash IP — the F1 FPEC erases by 1 KB page (FLASH->AR) and programs by
# half-word, vs the F4 sector/word FPEC. Reuses the M3/M4 startup (startup_sam3x.c)
# and the Cortex-M3 CMSIS core (cmsis/core), not the M4 core5.
CROSS      := arm-none-eabi-
MCPU       := -mcpu=cortex-m3 -mthumb
CPU_DEF    := -D__STM32F103xB__ -DSTM32F103xB
LINKER     := src/linker/stm32f103c8_bootzone.ld
CMSIS_CORE := cmsis/core
TARGET_INC := -Isrc/stm32f1/regs -Iconfig/targets/stm32f103c8 \
  -Isrc/stm32f1/driver/usart -Isrc/stm32f1/driver/flash
PORT_SRCS := \
  src/sam3x/startup_sam3x.c \
  src/stm32f1/hal_stm32f1.c \
  src/stm32f1/app_transport_stm32f1.c \
  src/stm32f1/driver/usart/driver_usart_stm32f1.c \
  src/stm32f1/driver/flash/driver_flash_stm32f1.c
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

# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Per-target build — TM4C123GH6PM (Texas Instruments Tiva C, Cortex-M4F). New ARM
# VENDOR (after Atmel/Microchip, ST, NXP, Raspberry Pi, Nordic, Silicon Labs).
# Particulars: 256 KB internal flash @0x00000000 programmed through the TI flash
# controller (FMA address / FMD data / FMC command with WRKEY=0xA442; 1 KB page
# erase, 32-bit word program), and a PL011-like polled UART0 on PA0/PA1 with SYSCTL
# run-mode clock gating. Uses cmsis/core5 (Cortex-M4) and a minimal hand-written
# device header (src/tm4c123/regs/tm4c123_regs.h) since the TI TivaWare header was
# not present. Reuses the ARMv7-M startup pattern (src/tm4c123/startup_tm4c123.c).
CROSS      := arm-none-eabi-
MCPU       := -mcpu=cortex-m4 -mthumb
CPU_DEF    := -D__TM4C123GH6PM__
LINKER     := src/linker/tm4c123_bootzone.ld
CMSIS_CORE := cmsis/core5
TARGET_INC := -Isrc/tm4c123/regs -Iconfig/targets/tm4c123 \
  -Isrc/tm4c123/driver/uart -Isrc/tm4c123/driver/flash
PORT_SRCS := \
  src/tm4c123/startup_tm4c123.c \
  src/tm4c123/hal_tm4c123.c \
  src/tm4c123/app_transport_tm4c123.c \
  src/tm4c123/driver/uart/driver_uart_tm4c123.c \
  src/tm4c123/driver/flash/driver_flash_tm4c123.c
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

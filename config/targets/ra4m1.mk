# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Per-target build — Renesas RA4M1 (R7FA4M1AB, Cortex-M4F). NEW ARM VENDOR (Renesas,
# 9th: after Atmel/Microchip, ST, NXP, Raspberry Pi, Nordic, Silicon Labs, Texas
# Instruments). This is the MCU of the Arduino UNO R4 (Minima/WiFi).
# Particulars: 256 KB code flash @0x00000000 programmed through the Renesas FACI/FCU
# code-flash command interface (FENTRYR P/E mode, FACI 0x20/0xD0 block erase = 2 KB,
# 0xE8/0xD0 program = 8-byte line; the precise FACI byte stream is a plausible,
# documented reconstruction — see the flash driver), a polled SCI2 async UART on
# P301/P302 with MSTPCRB clock gating + PFS pin mux, and a Renesas Option-Setting
# Memory (OFS0/OFS1 @0x400) emitted by the startup so the watchdogs stay OFF. Uses
# cmsis/core5 (Cortex-M4) and a minimal hand-written device header
# (src/ra4m1/regs/ra4m1_regs.h) since the Renesas FSP header was not present. Reuses
# the ARMv7-M startup pattern (src/ra4m1/startup_ra4m1.c).
CROSS      := arm-none-eabi-
MCPU       := -mcpu=cortex-m4 -mthumb
CPU_DEF    := -D__RA4M1__ -D__R7FA4M1AB__
LINKER     := src/linker/ra4m1_bootzone.ld
CMSIS_CORE := cmsis/core5
TARGET_INC := -Isrc/ra4m1/regs -Iconfig/targets/ra4m1 \
  -Isrc/ra4m1/driver/uart -Isrc/ra4m1/driver/flash
PORT_SRCS := \
  src/ra4m1/startup_ra4m1.c \
  src/ra4m1/hal_ra4m1.c \
  src/ra4m1/app_transport_ra4m1.c \
  src/ra4m1/driver/uart/driver_uart_ra4m1.c \
  src/ra4m1/driver/flash/driver_flash_ra4m1.c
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

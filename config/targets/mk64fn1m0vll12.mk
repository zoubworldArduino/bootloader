# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Per-target build — NXP/Freescale Kinetis MK64FN1M0VLL12 (Cortex-M4F, 1 MB / 256 KB).
# THIRD ARM vendor (after Atmel/Microchip and ST) and a FOURTH ARM flash IP: FTFE,
# commanded via the FCCOB register file, launched from RAM. Two Kinetis-isms handled
# in startup_mk64f.c: the reset watchdog disable and the flash config field @ 0x400.
# Vendored CMSIS device header (MK64F12.h, Freescale BSD-3 — see CREDITS.md).

CROSS      := arm-none-eabi-
MCPU       := -mcpu=cortex-m4 -mthumb
CPU_DEF    := -DCPU_MK64FN1M0VLL12
LINKER     := src/linker/mk64fn1m0_bootzone.ld
CMSIS_CORE := cmsis/core5

TARGET_INC := \
  -Isrc/kinetis/cmsis \
  -Iconfig/targets/mk64fn1m0vll12 \
  -Isrc/kinetis/driver/flash \
  -Isrc/kinetis/driver/uart

PORT_SRCS := \
  src/kinetis/startup_mk64f.c \
  src/kinetis/hal_mk64f.c \
  src/kinetis/app_transport_kinetis.c \
  src/kinetis/driver/flash/driver_flash_ftfe.c \
  src/kinetis/driver/uart/driver_uart_kinetis.c

APP ?= blhex
ifeq ($(APP),blhex)
  APP_SRCS := src/app/blhex/blhex_app.c src/library/blhex/blhex.c src/library/hexparse/hexparse.c
  TARGET_INC += -Isrc/library/blhex -Isrc/library/hexparse
else ifeq ($(APP),arduino)
  APP_SRCS := src/app/arduino/arduino_app.c src/library/samba/samba.c
  TARGET_INC += -Isrc/library/blhex -Isrc/library/hexparse
else
  $(error Unknown APP '$(APP)' — use blhex or arduino)
endif

TARGET_SRCS := $(PORT_SRCS) $(APP_SRCS)

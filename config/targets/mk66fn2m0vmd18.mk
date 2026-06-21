# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Per-target build — NXP/Freescale Kinetis MK66FN2M0VMD18 (Cortex-M4F, 2 MB / 256 KB).
# SIBLING of the MK64FN1M0: SAME FTFE flash IP (4 KB sector erase / 8 B phrase program,
# FCCOB command interface, launched from RAM). It therefore reuses the MK64 FTFE flash
# driver, UART0 driver, Cortex-M4 startup (watchdog disable + flash config field @ 0x400),
# HAL and transport binding ALL VERBATIM — only the flash size (2 MB vs 1 MB), the CMSIS
# device header and the linker MEMORY length differ. Vendored CMSIS device header
# (MK66F18.h, Freescale BSD-3 — see CREDITS.md).

CROSS      := arm-none-eabi-
MCPU       := -mcpu=cortex-m4 -mthumb
CPU_DEF    := -DCPU_MK66FN2M0VMD18
LINKER     := src/linker/mk66fn2m0_bootzone.ld
CMSIS_CORE := cmsis/core5

TARGET_INC := \
  -Isrc/kinetis/cmsis \
  -Iconfig/targets/mk66fn2m0vmd18 \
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

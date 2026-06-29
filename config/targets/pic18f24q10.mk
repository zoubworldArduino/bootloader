# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Per-target build — PIC18F24Q10 (Microchip modern NVM-controller PIC18, 8-bit Harvard).
# Toolchain: Microchip XC8 (xc8-cc), NOT gcc — so this target is NOT in the gcc
# `make TARGET=` sweep; build it via scripts/build_xc_pic18.sh blhex PIC18F24Q10.
#
# STATUS: REAL BUILD. XC8 v3.10 + PIC18F-Q_DFP carry this part; src/pic18 drivers are
# generalized to its NVM engine + serial IP via src/pic18/regs/pic18_modern_regs.h.
#
#     xc8-cc -mcpu=18F24Q10 -mdfp=<PIC18F-Q_DFP>/xc8 -DBL_XC8 -D__PIC18F24Q10__ <src>... -o bootloader.hex

CROSS      := xc8-
MCPU       := -mcpu=18F24Q10
CPU_DEF    := -D__PIC18F24Q10__ -DBL_XC8
DFP        := /opt/microchip/mplabx/v6.30/packs/Microchip/PIC18F-Q_DFP/1.28.451/xc8
SPECS      :=
LDEXTRA    :=

TARGET_INC := \
  -Iconfig/targets/pic18f24q10 \
  -Isrc/pic18/regs \
  -Isrc/pic18/driver/eusart \
  -Isrc/pic18/driver/flash \
  -Isrc/pic18/driver/gpio

PORT_SRCS := \
  src/pic18/startup_pic18.c \
  src/pic18/hal_pic18.c \
  src/pic18/app_transport_pic18.c \
  src/pic18/driver/eusart/driver_eusart_pic18.c \
  src/pic18/driver/flash/driver_flash_pic18.c \
  src/pic18/driver/gpio/driver_gpio_pic18.c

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

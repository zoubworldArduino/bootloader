# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Per-target build — PIC18F46K50 (Microchip PIC18, 8-bit Harvard, EUSART, USB).
# DIFFERENT toolchain: Microchip XC8 (xc8-cc), NOT a gcc-like compiler.
#
# STATUS: WRITTEN, NOT COMPILABLE HERE. XC8 is ABSENT from this machine
# (`which xc8-cc xc8` → nothing), exactly like the AT32UC3 port. This target is NOT
# wired into the standard gcc build sweep: the top-level Makefile assumes a gcc-style
# CLI (-mmcu / -mcpu= as gcc, --specs, linker scripts), whereas XC8 uses a different
# invocation:
#
#     xc8-cc -mcpu=18F46K50 -D__XC8 -c <src>.c -o <obj>.p1
#     xc8-cc -mcpu=18F46K50 -D__XC8 <objs> -o bootloader.hex \
#            -Wl,-presetVec=0h -Wl,-pbootreg=...   # vector/region placement
#
# When XC8 is installed, define -D__XC8 so src/pic18/regs/pic18f46k50_regs.h yields to
# <xc.h> and the table-engine/RESET intrinsics go live. The variables below describe
# the source set / includes for reference and for an XC8-aware driver; the gcc path
# will skip this target.

CROSS      := xc8-           # Microchip XC8 (xc8-cc); NOT installed here
MCPU       := -mcpu=18F46K50
CPU_DEF    := -D__PIC18F46K50__ -D__XC8
SPECS      :=                # XC8: no gcc --specs
LDEXTRA    :=                # bootloader region placement is an XC8 linker option

TARGET_INC := \
  -Iconfig/targets/pic18f46k50 \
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

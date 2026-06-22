# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Per-target build — PIC18F45K50 (Microchip PIC18, 8-bit Harvard, EUSART, USB).
# DIFFERENT toolchain: Microchip XC8 (xc8-cc), NOT a gcc-like compiler — so this
# target is NOT wired into the gcc `make TARGET=` sweep. It has a dedicated build
# path: scripts/build_xc_pic18.sh (same pattern as build_xc_dspic.sh / build_xc_pic32.sh).
#
# STATUS: REAL BUILD. XC8 v3.10 is installed (/opt/microchip/xc8/v3.10/bin/xc8-cc) and
# the PIC18F-K DFP is local; it contains the PIC18F45K50 (the 46K50 is NOT in this DFP,
# but the 45K50 is the same USB 8-bit family — same EUSART, EECON/TBLPTR table engine,
# I/O ports — so the existing src/pic18/ drivers compile unchanged for it).
#
#     xc8-cc -mcpu=18F45K50 -mdfp=<PIC18F-K_DFP>/xc8 -DBL_XC8 <src>... -o bootloader.hex
#
# -DBL_XC8 makes src/pic18/regs/pic18f46k50_regs.h yield to <xc.h> (the DFP device
# header supplies every SFR for -mcpu); XC8 also auto-defines __XC8, which lights up
# the table-engine / RESET inline-asm intrinsics in the drivers. XC8 compiles+links in
# one device-aware flow (no gcc --specs / explicit linker script needed).

CROSS      := xc8-           # Microchip XC8 (xc8-cc)
MCPU       := -mcpu=18F45K50
CPU_DEF    := -D__PIC18F46K50__ -DBL_XC8   # part select (reuses 46K50 driver tree) + xc.h guard
DFP        := /opt/microchip/mplabx/v6.30/packs/Microchip/PIC18F-K_DFP/1.15.303/xc8
SPECS      :=                # XC8: no gcc --specs
LDEXTRA    :=                # bootloader region placement is an XC8 linker option

TARGET_INC := \
  -Iconfig/targets/pic18f45k50 \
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

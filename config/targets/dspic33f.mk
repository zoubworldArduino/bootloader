# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Per-target build — dsPIC33F "FJ" family (Microchip 16-bit DSC, original dsPIC33F
# core). Default device: dsPIC33FJ64GP706. The GP706 (general purpose) and MC706
# (motor control) parts differ only by motor-control peripherals, not by the
# bootloader path, so a single config/targets/dspic33f holds for all.
#
# ⚠️ Built for REAL with Microchip XC16 (xc16-gcc), whose CLI is NOT gcc-compatible
# (-mcpu=33FJ64GP706, device .gld passed explicitly). So this target is NOT wired into
# the standard gcc `make TARGET=` sweep; its real build path is
# scripts/build_xc_dspic33f.sh. See src/dspic33f.
#
# Flash model: the original dsPIC33F core has NO NVMADR registers — the NVM driver uses
# TBLPAG + the TBLWT write latches (XC16 __builtin_tblwtl/h + __builtin_write_NVM).
#
# Working recipe (XC16 v2.10 free mode):
#   scripts/build_xc_dspic33f.sh blhex 33FJ64GP706

CROSS      := xc16-                               # xc16-gcc / xc16-bin2hex
MCPU       := -mcpu=33FJ64GP706
CPU_DEF    := -D__dsPIC33FJ64GP706__ -D__dsPIC33F__
SPECS      :=                                     # XC16: own crt0, no --specs
LDEXTRA    :=                                     # device .gld passed by the script

TARGET_INC := \
  -Isrc/dspic33f \
  -Iconfig/targets/dspic33f \
  -Isrc/dspic33f/regs \
  -Isrc/dspic33f/driver/uart \
  -Isrc/dspic33f/driver/nvm \
  -Isrc/dspic33f/driver/gpio

PORT_SRCS := \
  src/dspic33f/startup_dspic33f.c \
  src/dspic33f/hal_dspic33f.c \
  src/dspic33f/app_transport_dspic33f.c \
  src/dspic33f/driver/uart/driver_uart_dspic33f.c \
  src/dspic33f/driver/nvm/driver_nvm_dspic33f.c \
  src/dspic33f/driver/gpio/driver_gpio_dspic33f.c

APP ?= blhex
ifeq ($(APP),blhex)
  APP_SRCS := src/app/blhex/blhex_app.c src/library/blhex/blhex.c src/library/hexparse/hexparse.c
  TARGET_INC += -Isrc/library/blhex -Isrc/library/hexparse
else
  $(error dsPIC33F demo uses APP=blhex)
endif

TARGET_SRCS := $(PORT_SRCS) $(APP_SRCS)

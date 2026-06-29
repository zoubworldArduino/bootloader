# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Per-target build — dsPIC33E "EP" family (Microchip 16-bit DSC, enhanced dsPIC33E
# core). Default device: dsPIC33EP256MU806. The MU(USB)/GP(general)/MC(motor) variants
# share the bootloader path, so a single config/targets/dspic33e holds for all.
#
# ⚠️ Built for REAL with Microchip XC16 (xc16-gcc), whose CLI is NOT gcc-compatible.
# This target is NOT wired into the gcc `make TARGET=` sweep; its real build path is
# scripts/build_xc_dspic33e.sh. See src/dspic33e.
#
# Flash model: NVMADR/NVMADRU select the destination; row data is loaded into the
# TBLWT write latches (no NVMSRCADR) — XC16 __builtin_tblwtl/h + __builtin_write_NVM.
#
# NOTE: 33EP parts emit benign device-inherent "extended pointer" diagnostics from the
# shared core/library code (EDS large-data memory model); these are NOT new code defects
# and do NOT appear on 33CH/33F/33CK.
#
# Working recipe (XC16 v2.10 free mode):
#   scripts/build_xc_dspic33e.sh blhex 33EP256MU806

CROSS      := xc16-                               # xc16-gcc / xc16-bin2hex
MCPU       := -mcpu=33EP256MU806
CPU_DEF    := -D__dsPIC33EP256MU806__ -D__dsPIC33E__
SPECS      :=
LDEXTRA    :=

TARGET_INC := \
  -Isrc/dspic33e \
  -Iconfig/targets/dspic33e \
  -Isrc/dspic33e/regs \
  -Isrc/dspic33e/driver/uart \
  -Isrc/dspic33e/driver/nvm \
  -Isrc/dspic33e/driver/gpio

PORT_SRCS := \
  src/dspic33e/startup_dspic33e.c \
  src/dspic33e/hal_dspic33e.c \
  src/dspic33e/app_transport_dspic33e.c \
  src/dspic33e/driver/uart/driver_uart_dspic33e.c \
  src/dspic33e/driver/nvm/driver_nvm_dspic33e.c \
  src/dspic33e/driver/gpio/driver_gpio_dspic33e.c

APP ?= blhex
ifeq ($(APP),blhex)
  APP_SRCS := src/app/blhex/blhex_app.c src/library/blhex/blhex.c src/library/hexparse/hexparse.c
  TARGET_INC += -Isrc/library/blhex -Isrc/library/hexparse
else
  $(error dsPIC33E demo uses APP=blhex)
endif

TARGET_SRCS := $(PORT_SRCS) $(APP_SRCS)

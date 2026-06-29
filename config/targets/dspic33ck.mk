# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Per-target build — dsPIC33CK family (Microchip 16-bit DSC, single-core dsPIC33C).
# Default device: dsPIC33CK64MP105. MP(general)/MC(motor) share the bootloader path,
# so a single config/targets/dspic33ck holds for all.
#
# ⚠️ Built for REAL with Microchip XC16 (xc16-gcc), whose CLI is NOT gcc-compatible.
# This target is NOT wired into the gcc `make TARGET=` sweep; its real build path is
# scripts/build_xc_dspic33ck.sh. See src/dspic33ck.
#
# dsPIC33CK = single-core dsPIC33C: same FLAT NVM model as the dual-core 33CH master
# core (NVMADR/NVMADRU + NVMSRCADR row source) but at different SFR addresses, plus the
# NEW high-baud UART IP (UxMODE/UxSTAH FIFO) — hence a separate port. The single-master
# dsPIC33CH64/128MP202 reuse src/dspic (see config/targets/dspic33ch.mk) instead.
#
# Working recipe (XC16 v2.10 free mode):
#   scripts/build_xc_dspic33ck.sh blhex 33CK64MP105

CROSS      := xc16-                               # xc16-gcc / xc16-bin2hex
MCPU       := -mcpu=33CK64MP105
CPU_DEF    := -D__dsPIC33CK64MP105__ -D__dsPIC33CK__
SPECS      :=
LDEXTRA    :=

TARGET_INC := \
  -Isrc/dspic33ck \
  -Iconfig/targets/dspic33ck \
  -Isrc/dspic33ck/regs \
  -Isrc/dspic33ck/driver/uart \
  -Isrc/dspic33ck/driver/nvm \
  -Isrc/dspic33ck/driver/gpio

PORT_SRCS := \
  src/dspic33ck/startup_dspic33ck.c \
  src/dspic33ck/hal_dspic33ck.c \
  src/dspic33ck/app_transport_dspic33ck.c \
  src/dspic33ck/driver/uart/driver_uart_dspic33ck.c \
  src/dspic33ck/driver/nvm/driver_nvm_dspic33ck.c \
  src/dspic33ck/driver/gpio/driver_gpio_dspic33ck.c

APP ?= blhex
ifeq ($(APP),blhex)
  APP_SRCS := src/app/blhex/blhex_app.c src/library/blhex/blhex.c src/library/hexparse/hexparse.c
  TARGET_INC += -Isrc/library/blhex -Isrc/library/hexparse
else
  $(error dsPIC33CK demo uses APP=blhex)
endif

TARGET_SRCS := $(PORT_SRCS) $(APP_SRCS)

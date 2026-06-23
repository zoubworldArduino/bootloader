# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Per-target build — dsPIC33AK family (Microchip dsPIC33A core, NEW generation, 16-bit
# DSC). Two pin-compatible groups, same core/drivers:
#   - "TQFP/QFN-64-4" (64-pin): dsPIC33AK{256,512}{MC,MPS}{206,506}
#   - "48p-2"        (48-pin): dsPIC33AK{256,512}{MC,MPS}{205,505}
# Default device: dsPIC33AK512MC206 (pass 33AK512MC205 etc. for 48-pin). Single-core
# (NOT the master/slave dsPIC33CH).
#
# ⚠️ Built for REAL with the Microchip XC-DSC compiler (xc-dsc-gcc), whose CLI follows
# the Microchip flow (-mcpu=33AK..., -mdfp=<DFP>, device .gld passed explicitly) and is
# NOT gcc-compatible. So this target is NOT wired into the standard gcc `make TARGET=`
# sweep; its real build path is scripts/build_xc_dspic33ak.sh. See src/dspic33ak/README.md.
#
# Working recipe (XC-DSC v3.31.01 free mode + dsPIC33AK-MC DFP 1.4.172):
#   CC=/opt/microchip/xc-dsc/v3.31.01/bin/xc-dsc-gcc
#   DFP=/opt/microchip/mplabx/v6.30/packs/Microchip/dsPIC33AK-MC_DFP/1.4.172/xc16
#   $CC -mcpu=33AK512MC206 -mdfp=$DFP -O1 -Wall $(TARGET_INC) -DBL_XC_DSC -c f.c -o f.o
#   $CC -mcpu=33AK512MC206 -mdfp=$DFP $(OBJS) -o bootloader.elf \
#       -Wl,--script,$DFP/support/dsPIC33A/gld/p33AK512MC206.gld
#   xc-dsc-bin2hex bootloader.elf ; xc-dsc-size bootloader.elf

CROSS      := xc-dsc-                             # xc-dsc-gcc / xc-dsc-bin2hex
MCPU       := -mcpu=33AK512MC206
CPU_DEF    := -D__dsPIC33AK512MC206__ -DBL_XC_DSC
SPECS      :=                                     # XC-DSC: own crt0, no --specs
LDEXTRA    :=                                     # device .gld passed by the script

TARGET_INC := \
  -Isrc/dspic33ak \
  -Iconfig/targets/dspic33ak \
  -Isrc/dspic33ak/regs \
  -Isrc/dspic33ak/driver/uart \
  -Isrc/dspic33ak/driver/nvm \
  -Isrc/dspic33ak/driver/gpio

PORT_SRCS := \
  src/dspic33ak/startup_dspic33ak.c \
  src/dspic33ak/hal_dspic33ak.c \
  src/dspic33ak/app_transport_dspic33ak.c \
  src/dspic33ak/driver/uart/driver_uart_dspic33ak.c \
  src/dspic33ak/driver/nvm/driver_nvm_dspic33ak.c \
  src/dspic33ak/driver/gpio/driver_gpio_dspic33ak.c

APP ?= blhex
ifeq ($(APP),blhex)
  APP_SRCS := src/app/blhex/blhex_app.c src/library/blhex/blhex.c src/library/hexparse/hexparse.c
  TARGET_INC += -Isrc/library/blhex -Isrc/library/hexparse
else
  $(error dsPIC33AK demo uses APP=blhex)
endif

TARGET_SRCS := $(PORT_SRCS) $(APP_SRCS)

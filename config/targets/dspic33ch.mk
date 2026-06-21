# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Per-target build — dsPIC33CH512MP508 (Microchip 16-bit DSC). 6th ISA family: dsPIC.
# Requested as "dsPIC32CH" (no such part); closest real = dsPIC33CH. Master core only.
#
# ⚠️ Needs the Microchip MPLAB XC16 compiler (xc16-gcc) + Microchip device headers
# (<xc.h> for -mcpu=33CH512MP508), NEITHER of which is installed here. The build CLI
# also differs from gcc (no -mmcu/-mcpu= arm/avr form; XC16 uses -mcpu=33CH512MP508 and
# -omf=elf, links via xc16-gcc + a Microchip linker script). So this target is NOT wired
# into the standard gcc build sweep — it is excluded like at32uc3a0512.
# See src/dspic/README.md.
#
# Example XC16 invocation (when XC16 is installed):
#   xc16-gcc -mcpu=33CH512MP508 -omf=elf -O1 \
#     -Iconfig/targets/dspic33ch -Isrc/dspic/regs \
#     -Isrc/dspic/driver/uart -Isrc/dspic/driver/nvm -Isrc/dspic/driver/gpio \
#     $(PORT_SRCS) $(APP_SRCS) -o bootloader.elf \
#     -Wl,--script=p33CH512MP508_master.gld
#   xc16-bin2hex bootloader.elf

CROSS      := xc16-                              # xc16-gcc / xc16-bin2hex (ABSENT here)
MCPU       := -mcpu=33CH512MP508
CPU_DEF    := -D__dsPIC33CH512MP508__ -D__dsPIC33CH__ -omf=elf
SPECS      :=                                    # XC16: no --specs; uses its own crt0
LDEXTRA    :=                                    # XC16 linker script (p33CH...master.gld)

TARGET_INC := \
  -Isrc/dspic \
  -Iconfig/targets/dspic33ch \
  -Isrc/dspic/regs \
  -Isrc/dspic/driver/uart \
  -Isrc/dspic/driver/nvm \
  -Isrc/dspic/driver/gpio

PORT_SRCS := \
  src/dspic/startup_dspic33ch.c \
  src/dspic/hal_dspic33ch.c \
  src/dspic/app_transport_dspic33ch.c \
  src/dspic/driver/uart/driver_uart_dspic33ch.c \
  src/dspic/driver/nvm/driver_nvm_dspic33ch.c \
  src/dspic/driver/gpio/driver_gpio_dspic33ch.c

APP ?= blhex
ifeq ($(APP),blhex)
  APP_SRCS := src/app/blhex/blhex_app.c src/library/blhex/blhex.c src/library/hexparse/hexparse.c
  TARGET_INC += -Isrc/library/blhex -Isrc/library/hexparse
else
  $(error dsPIC33CH demo uses APP=blhex)
endif

TARGET_SRCS := $(PORT_SRCS) $(APP_SRCS)

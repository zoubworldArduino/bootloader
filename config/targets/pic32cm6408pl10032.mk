# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Per-target build — PIC32CM6408PL10032 (Microchip, Cortex-M0+ / ARMv6-M,
# PL10 general-purpose family, 32-pin). Like the PIC32CM MC sibling it is a
# Cortex-M0+ member of the SAM platform with the SAMC21-generation SERCOM,
# NVMCTRL (family U2207: command-in-CTRLA, half-word ADDR, 256 B ROW erase,
# 64 B page), PORT, GCLK-PCHCTRL, MCLK and OSCCTRL IP — so it reuses the shared
# FLAT src/pic32cm drivers AND the M0+ sibling header (pic32cm_mc_regs.h)
# unchanged. 64 KB flash @ 0x0, 8 KB SRAM @ 0x20000000. Register BASE ADDRESSES
# are PIC32CM-plausible placeholders pending the official DFP (compile+link
# verified).

CROSS      := arm-none-eabi-
MCPU       := -mcpu=cortex-m0plus -mthumb
CPU_DEF    := -D__PIC32CM6408PL10032__
LINKER     := src/linker/pic32cm6408pl10032_bootzone.ld

TARGET_INC := \
  -Isrc/pic32cm/cmsis \
  -Iconfig/targets/pic32cm6408pl10032 \
  -Isrc/pic32cm/driver/port \
  -Isrc/pic32cm/driver/nvmctrl \
  -Isrc/pic32cm/driver/clock \
  -Isrc/pic32cm/driver/sercom

# CPU port: shared FLAT PIC32CM drivers (startup/port/nvmctrl/clock/sercom) + the
# PIC32CM transport binding. All flat-register, M0+ core.
PORT_SRCS := \
  src/pic32cm/startup_pic32cm.c \
  src/pic32cm/hal_pic32cm.c \
  src/pic32cm/app_transport_pic32cm.c \
  src/pic32cm/driver/port/driver_port_pic32cm.c \
  src/pic32cm/driver/nvmctrl/driver_nvmctrl_pic32cm.c \
  src/pic32cm/driver/clock/driver_clock_pic32cm.c \
  src/pic32cm/driver/sercom/driver_sercom_pic32cm.c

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

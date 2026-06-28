# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Per-target build — PIC32CM5164LS00048 (Microchip, Cortex-M23 / ARMv8-M baseline,
# TrustZone). PIC32CM LS is the secure (TrustZone-M) Cortex-M23 member of the SAM
# platform — the SAML10/SAML11-class part scaled up: SAML-generation SERCOM/NVMCTRL
# (module family U2802, 256 B row erase, half-word ADDR, command-in-CTRLA)/PORT/
# GCLK-PCHCTRL/MCLK/OSCCTRL IP. The CPU core is ARMv8-M baseline (core_cm23.h, in
# the CMSIS-5 'core5' tree like the M4/M33 targets), selected with -mcpu=cortex-m23.
# No Microchip DFP was reachable, so this port uses a hand-written FLAT device
# header (src/pic32cm/cmsis/pic32cm_ls_regs.h) and the shared FLAT src/pic32cm
# drivers, which compile unchanged against either PIC32CM core. TrustZone is
# ignored: the device boots Secure and the bootloader runs Secure with full access
# (no SAU/IDAU, no NSC veneers). 512 KB flash @ 0x0, 64 KB SRAM @ 0x20000000.
# Register BASE ADDRESSES are PIC32CM-plausible placeholders pending the official
# DFP (compile+link verified).

CROSS      := arm-none-eabi-
MCPU       := -mcpu=cortex-m23 -mthumb
CPU_DEF    := -D__PIC32CM5164LS00048__
LINKER     := src/linker/pic32cm5164ls00048_bootzone.ld
CMSIS_CORE := cmsis/core5        # core_cm23.h (ARMv8-M baseline) lives in CMSIS-5

TARGET_INC := \
  -Isrc/pic32cm/cmsis \
  -Iconfig/targets/pic32cm5164ls00048 \
  -Isrc/pic32cm/driver/port \
  -Isrc/pic32cm/driver/nvmctrl \
  -Isrc/pic32cm/driver/clock \
  -Isrc/pic32cm/driver/sercom

# CPU port: shared FLAT PIC32CM drivers (startup/port/nvmctrl/clock/sercom) + the
# PIC32CM transport binding. All flat-register, M23 core.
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

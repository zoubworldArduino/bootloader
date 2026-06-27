# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Per-target build — PIC32CK2051SG01100 (Microchip, Cortex-M33 / ARMv8-M mainline,
# TrustZone). First M33 port: the CPU core is ARMv8-M mainline (core_cm33.h, in the
# CMSIS-5 'core5' tree like the M23/M4 targets), selected with -mcpu=cortex-m33.
# No Microchip DFP was reachable, so this port uses a hand-written FLAT device
# header (src/pic32ck/cmsis/pic32ck_regs.h) and its own flat PORT/SERCOM/clock
# drivers (cf. SAML11), with a SAME51-generation U2409-style NVMCTRL (8 KB block
# erase, command-in-CTRLB, byte ADDR). TrustZone is ignored: the device boots Secure
# and the bootloader runs Secure with full access (no SAU/IDAU, no NSC veneers).
# 2 MB flash @ 0x0, 256 KB SRAM @ 0x20000000. Register BASE ADDRESSES are
# PIC32CK-plausible placeholders pending the official DFP (compile+link verified).

CROSS      := arm-none-eabi-
MCPU       := -mcpu=cortex-m33 -mthumb
CPU_DEF    := -D__PIC32CK2051SG01100__
LINKER     := src/linker/pic32ck2051sg01100_bootzone.ld
CMSIS_CORE := cmsis/core5        # core_cm33.h (ARMv8-M mainline) lives in CMSIS-5

TARGET_INC := \
  -Isrc/pic32ck/cmsis \
  -Iconfig/targets/pic32ck2051sg01100 \
  -Isrc/pic32ck/driver/port \
  -Isrc/pic32ck/driver/nvmctrl \
  -Isrc/pic32ck/driver/clock \
  -Isrc/pic32ck/driver/sercom

# CPU port: hand-written FLAT PIC32CK drivers (startup/port/nvmctrl/clock/sercom) +
# the PIC32CK transport binding. All flat-register, M33 core.
PORT_SRCS := \
  src/pic32ck/startup_pic32ck.c \
  src/pic32ck/hal_pic32ck.c \
  src/pic32ck/app_transport_pic32ck.c \
  src/pic32ck/driver/port/driver_port_pic32ck.c \
  src/pic32ck/driver/nvmctrl/driver_nvmctrl_pic32ck.c \
  src/pic32ck/driver/clock/driver_clock_pic32ck.c \
  src/pic32ck/driver/sercom/driver_sercom_pic32ck.c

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

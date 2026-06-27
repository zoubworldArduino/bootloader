# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Per-target build — ATSAML11E16A (Microchip, Cortex-M23 / ARMv8-M baseline,
# TrustZone). First M23 port: the CPU core is ARMv8-M baseline (core_cm23.h, in the
# CMSIS-5 'core5' tree like the M4 targets), selected with -mcpu=cortex-m23. The
# device CMSIS header is a hand-written FLAT header (no DFP), so this port uses its
# own flat NVMCTRL/PORT/SERCOM/clock drivers (cf. driver_port_saml11) instead of the
# SAMD .reg/.bit union drivers. TrustZone is ignored: the device boots Secure and the
# bootloader runs Secure with full access (no SAU/IDAU, no NSC veneers).
# 64 KB flash @ 0x0, 16 KB SRAM. NVMCTRL U2802 (half-word ADDR, 64 B page / 256 B row).

CROSS      := arm-none-eabi-
MCPU       := -mcpu=cortex-m23 -mthumb
CPU_DEF    := -D__SAML11E16A__
LINKER     := src/linker/saml11e16a_bootzone.ld
CMSIS_CORE := cmsis/core5        # core_cm23.h (ARMv8-M baseline) lives in CMSIS-5

TARGET_INC := \
  -Isrc/saml11/cmsis \
  -Iconfig/targets/atsaml11e16a \
  -Isrc/saml11/driver/port \
  -Isrc/saml11/driver/nvmctrl \
  -Isrc/saml11/driver/clock \
  -Isrc/saml11/driver/sercom

# CPU port: existing FLAT SAML11 drivers (startup/port/nvmctrl) + new hal/clock/
# sercom + the SAML11 transport binding. All flat-register, M23 core.
PORT_SRCS := \
  src/saml11/startup_saml11.c \
  src/saml11/hal_saml11.c \
  src/saml11/app_transport_saml11.c \
  src/saml11/driver/port/driver_port_saml11.c \
  src/saml11/driver/nvmctrl/driver_nvmctrl_U2802.c \
  src/saml11/driver/clock/driver_clock_saml11.c \
  src/saml11/driver/sercom/driver_sercom_saml11.c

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

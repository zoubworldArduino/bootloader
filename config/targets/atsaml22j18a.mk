# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Per-target build — ATSAML22J18A (Cortex-M0+, low-power, 256 KB / 32 KB). The SAML22
# is the segment-LCD low-power Atmel cousin of the SAML21: it REUSES the SAMD NVMCTRL
# (U2207, 256 B row erase / 64 B page) and PORT (U2210) drivers and the SAMD startup
# verbatim. Its register field layouts are bit-identical to the SAML21, so the vendored
# SAML22 CMSIS reuses the SAML21 union register-field headers (-Isrc/saml21/cmsis) and
# only carries the SAML22 base-address map + GCLK IDs. Differences vs SAML21: the
# J-package has only SERCOM0..3 (all on APBC, SERCOM0 at APBC bit 1 — EVSYS takes bit
# 0), and the peripheral base addresses differ — both handled by the SAML22 SERCOM
# driver + device header. Clock = OSC16M @ 16 MHz (GCLK PCHCTRL / MCLK). cmsis/core
# (Cortex-M0+).

CROSS      := arm-none-eabi-
MCPU       := -mcpu=cortex-m0plus -mthumb
CPU_DEF    := -D__SAML22J18A__
LINKER     := src/linker/saml22j18a_bootzone.ld
CMSIS_CORE := cmsis/core

TARGET_INC := \
  -Isrc/saml22/cmsis \
  -Isrc/saml21/cmsis \
  -Iconfig/targets/atsaml22j18a \
  -Isrc/samd20/driver/port \
  -Isrc/samd20/driver/nvmctrl \
  -Isrc/saml22/driver/clock \
  -Isrc/samd21/driver/sercom

PORT_SRCS := \
  src/samd20/startup/startup_samd20.c \
  src/saml22/hal_saml22.c \
  src/samd20/app_transport_samd.c \
  src/samd20/driver/port/driver_port_U2210.c \
  src/samd20/driver/nvmctrl/driver_nvmctrl_U2207.c \
  src/saml22/driver/clock/driver_clock_saml22.c \
  src/saml22/driver/sercom/driver_sercom_saml22.c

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

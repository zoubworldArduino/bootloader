# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Per-target build — ATSAML21J18B (Cortex-M0+, low-power, 256 KB / 32 KB). SAML21 is
# the low-power Atmel cousin of SAMD21: it REUSES the SAMD NVMCTRL (U2207) and PORT
# (U2210) drivers, the SAMD startup, and the shared SERCOM transport binding verbatim.
# Only the clock differs (OSC16M @ 16 MHz, GCLK PCHCTRL / MCLK like SAMC21), and the
# SERCOM APB enable is per-instance (SERCOM0..4 on APBC, SERCOM5 on APBD).

CROSS      := arm-none-eabi-
MCPU       := -mcpu=cortex-m0plus -mthumb
CPU_DEF    := -D__SAML21J18B__
LINKER     := src/linker/saml21j18b_bootzone.ld

TARGET_INC := \
  -Isrc/saml21/cmsis \
  -Iconfig/targets/atsaml21j18b \
  -Isrc/samd20/driver/port \
  -Isrc/samd20/driver/nvmctrl \
  -Isrc/saml21/driver/clock \
  -Isrc/samd21/driver/sercom

PORT_SRCS := \
  src/samd20/startup/startup_samd20.c \
  src/saml21/hal_saml21.c \
  src/samd20/app_transport_samd.c \
  src/samd20/driver/port/driver_port_U2210.c \
  src/samd20/driver/nvmctrl/driver_nvmctrl_U2207.c \
  src/saml21/driver/clock/driver_clock_saml21.c \
  src/saml21/driver/sercom/driver_sercom_saml21.c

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

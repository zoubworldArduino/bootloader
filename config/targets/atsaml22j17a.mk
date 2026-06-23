# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Per-target build — ATSAML22J17A (Cortex-M0+, low-power, 128 KB / 16 KB). Same SAML22
# family as atsaml22j18a.mk — reuses the SAMD U2207 NVMCTRL + U2210 PORT drivers and
# the SAML21 union register-field headers; SERCOM0..3 + OSC16M clock are SAML22-specific.
# Differs only in flash/RAM size (linker + CMSIS FLASH_SIZE). cmsis/core (Cortex-M0+).

CROSS      := arm-none-eabi-
MCPU       := -mcpu=cortex-m0plus -mthumb
CPU_DEF    := -D__SAML22J17A__
LINKER     := src/linker/saml22j17a_bootzone.ld
CMSIS_CORE := cmsis/core

TARGET_INC := \
  -Isrc/saml22/cmsis \
  -Isrc/saml21/cmsis \
  -Iconfig/targets/atsaml22j17a \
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

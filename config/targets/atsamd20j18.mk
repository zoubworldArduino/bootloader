# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Per-target build settings — ATSAMD20J18 (USART / arduino-like, boot zone).

CROSS      := arm-none-eabi-
MCPU       := -mcpu=cortex-m0plus -mthumb
CPU_DEF    := -D__SAMD20J18__
LINKER     := src/linker/samd20j18_bootzone.ld

# Include dirs for this target (device CMSIS, port drivers, config).
TARGET_INC := \
  -Isrc/samd20/cmsis \
  -Iconfig/targets/atsamd20j18 \
  -Isrc/samd20/driver/gclk \
  -Isrc/samd20/driver/port \
  -Isrc/samd20/driver/nvmctrl \
  -Isrc/samd20/driver/sercom

# CPU port (always) — driver layer + startup + hal.
PORT_SRCS := \
  src/samd20/startup/startup_samd20.c \
  src/samd20/hal_samd20.c \
  src/samd20/app_transport_samd.c \
  src/samd20/driver/gclk/driver_gclk_U2102.c \
  src/samd20/driver/port/driver_port_U2210.c \
  src/samd20/driver/nvmctrl/driver_nvmctrl_U2207.c \
  src/samd20/driver/sercom/driver_sercom_U2201.c

# Selected application personality (APP=arduino|blhex). One CPU + one app per binary.
APP ?= arduino
ifeq ($(APP),arduino)
  APP_SRCS := src/app/arduino/arduino_app.c src/library/samba/samba.c
  TARGET_INC += -Isrc/library/blhex -Isrc/library/hexparse
else ifeq ($(APP),blhex)
  APP_SRCS := src/app/blhex/blhex_app.c src/library/blhex/blhex.c src/library/hexparse/hexparse.c
  TARGET_INC += -Isrc/library/blhex -Isrc/library/hexparse
else ifeq ($(APP),gateway)
  APP_SRCS  := src/app/gateway/gateway_app.c
  PORT_SRCS += src/samd20/driver/sercom/driver_sercom_i2c_U2201.c   # gateway needs both
else
  $(error Unknown APP '$(APP)' — use arduino, blhex or gateway)
endif

# Transport selection (TRANSPORT=usart|i2c). USART is built in; I2C adds its driver.
TRANSPORT ?= usart
ifeq ($(TRANSPORT),i2c)
  CPU_DEF += -DBL_TRANSPORT_I2C
  PORT_SRCS += src/samd20/driver/sercom/driver_sercom_i2c_U2201.c
else ifeq ($(TRANSPORT),spi)
  CPU_DEF += -DBL_TRANSPORT_SPI
  PORT_SRCS += src/samd20/driver/sercom/driver_sercom_spi_U2201.c
endif

TARGET_SRCS := $(PORT_SRCS) $(APP_SRCS)

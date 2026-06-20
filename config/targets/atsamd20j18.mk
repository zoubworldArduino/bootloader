# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Per-target build settings — ATSAMD20J18 (USART / arduino-like, boot zone).

CROSS      := arm-none-eabi-
MCPU       := -mcpu=cortex-m0plus -mthumb
CPU_DEF    := -D__SAMD20J18__
LINKER     := linker/samd20j18_bootzone.ld

# Include dirs for this target (device CMSIS, port drivers, config).
TARGET_INC := \
  -Isrc/samd20/cmsis \
  -Iconfig/targets/atsamd20j18 \
  -Isrc/samd20/driver/gclk \
  -Isrc/samd20/driver/port \
  -Isrc/samd20/driver/nvmctrl \
  -Isrc/samd20/driver/sercom

# Target (CPU port) + selected app sources.
TARGET_SRCS := \
  src/samd20/startup/startup_samd20.c \
  src/samd20/hal_samd20.c \
  src/samd20/driver/gclk/driver_gclk_U2102.c \
  src/samd20/driver/port/driver_port_U2210.c \
  src/samd20/driver/nvmctrl/driver_nvmctrl_U2207.c \
  src/samd20/driver/sercom/driver_sercom_U2201.c \
  src/app/arduino/arduino_app.c \
  src/library/samba/samba.c

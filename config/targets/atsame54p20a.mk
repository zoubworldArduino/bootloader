# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Per-target build — ATSAME54P20A (Cortex-M4F, 1 MB flash / 256 KB RAM). NEAR-CLONE
# of the SAME51J20A: SAME flash IP (NVMCTRL U2409, 8 KB block erase / 512 B page),
# SAME PORT (U2210), SAME GCLK PCHCTRL / MCLK clocking, SAME 48 MHz DFLL reset clock.
# Differences: 8 SERCOM instances (vs 6 on the J-package) and more pins. So it reuses
# the SAME51 nvmctrl + clock drivers verbatim, the M3/M4 startup, the SAMD PORT driver
# and SAMD app_transport binding, and only carries a SAME54 SERCOM table (0..7).
# Vendored SAME54P20A CMSIS device headers (Apache-2.0, Atmel/Microchip — see CREDITS.md).

CROSS      := arm-none-eabi-
MCPU       := -mcpu=cortex-m4 -mthumb
CPU_DEF    := -D__SAME54P20A__
LINKER     := src/linker/same54p20a_bootzone.ld
CMSIS_CORE := cmsis/core5

TARGET_INC := \
  -Isrc/same54/cmsis \
  -Iconfig/targets/atsame54p20a \
  -Isrc/samd20/driver/port \
  -Isrc/same51/driver/nvmctrl \
  -Isrc/same51/driver/clock \
  -Isrc/samd21/driver/sercom

PORT_SRCS := \
  src/sam3x/startup_sam3x.c \
  src/same54/hal_same54.c \
  src/samd20/app_transport_samd.c \
  src/samd20/driver/port/driver_port_U2210.c \
  src/same51/driver/nvmctrl/driver_nvmctrl_U2409.c \
  src/same51/driver/clock/driver_clock_same51.c \
  src/same54/driver/sercom/driver_sercom_same54.c

APP ?= blhex
ifeq ($(APP),blhex)
  APP_SRCS := src/app/blhex/blhex_app.c src/library/blhex/blhex.c src/library/hexparse/hexparse.c
  TARGET_INC += -Isrc/library/blhex -Isrc/library/hexparse
else ifeq ($(APP),arduino)
  APP_SRCS := src/app/arduino/arduino_app.c src/library/samba/samba.c
  TARGET_INC += -Isrc/library/blhex -Isrc/library/hexparse
else ifeq ($(APP),usb-dfu)
  APP_SRCS := src/app/usb_dfu/usb_dfu_app.c \
              src/library/usb/usb_device.c src/library/usb/dfu.c \
              src/samd21/driver/usb/driver_usb_sam.c
  TARGET_INC += -Isrc/library/usb
else ifeq ($(APP),usb-uf2)
  APP_SRCS := src/app/usb_uf2/usb_uf2_app.c \
              src/library/usb/usb_device.c src/library/usb/uf2.c src/library/usb/uf2_msc.c \
              src/samd21/driver/usb/driver_usb_sam.c
  TARGET_INC += -Isrc/library/usb
else ifeq ($(APP),usb-hid)
  APP_SRCS := src/app/usb_hid/usb_hid_app.c \
              src/library/usb/usb_device.c src/library/usb/hid.c \
              src/samd21/driver/usb/driver_usb_sam.c
  TARGET_INC += -Isrc/library/usb
else
  $(error Unknown APP '$(APP)' — use blhex, arduino, usb-dfu, usb-uf2 or usb-hid)
endif

TARGET_SRCS := $(PORT_SRCS) $(APP_SRCS)

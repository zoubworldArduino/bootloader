# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Per-target build — ATSAME53J19A (Cortex-M4F, 512 KB flash / 192 KB RAM). Exact
# sibling of the SAME51 family — see atsame53j20a.mk. Reuses the SAME51 clock +
# U2409 NVMCTRL + SERCOM drivers and the SAMD PORT driver verbatim; differs only in
# flash/RAM size (handled by the linker + CMSIS FLASH_SIZE). CMSIS-5 core (Cortex-M4).

CROSS      := arm-none-eabi-
MCPU       := -mcpu=cortex-m4 -mthumb
CPU_DEF    := -D__SAME53J19A__
LINKER     := src/linker/same53j19a_bootzone.ld
CMSIS_CORE := cmsis/core5

TARGET_INC := \
  -Isrc/same53/cmsis \
  -Isrc/same51/cmsis \
  -Iconfig/targets/atsame53j19a \
  -Isrc/samd20/driver/port \
  -Isrc/same51/driver/nvmctrl \
  -Isrc/same51/driver/clock \
  -Isrc/samd21/driver/sercom

PORT_SRCS := \
  src/sam3x/startup_sam3x.c \
  src/same53/hal_same53.c \
  src/samd20/app_transport_samd.c \
  src/samd20/driver/port/driver_port_U2210.c \
  src/same51/driver/nvmctrl/driver_nvmctrl_U2409.c \
  src/same51/driver/clock/driver_clock_same51.c \
  src/same51/driver/sercom/driver_sercom_same51.c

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

# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Per-target build — ATSAMD21G18A. Demonstrates cross-CPU driver reuse: gclk/port/
# nvmctrl/startup/hal are the SAME files as SAMD20; only SERCOM is SAMD21-specific.

CROSS      := arm-none-eabi-
MCPU       := -mcpu=cortex-m0plus -mthumb
CPU_DEF    := -D__SAMD21G18A__
LINKER     := src/linker/samd21g18a_bootzone.ld

TARGET_INC := \
  -Isrc/samd21/cmsis \
  -Iconfig/targets/atsamd21g18a \
  -Isrc/samd20/driver/gclk \
  -Isrc/samd20/driver/port \
  -Isrc/samd20/driver/nvmctrl \
  -Isrc/samd21/driver/sercom

# CPU port: 4 shared SAMD2x drivers + startup + hal (reused) + SAMD21 SERCOM (new).
PORT_SRCS := \
  src/samd20/startup/startup_samd20.c \
  src/samd20/hal_samd20.c \
  src/samd20/app_transport_samd.c \
  src/samd20/driver/gclk/driver_gclk_U2102.c \
  src/samd20/driver/port/driver_port_U2210.c \
  src/samd20/driver/nvmctrl/driver_nvmctrl_U2207.c \
  src/samd21/driver/sercom/driver_sercom_U2201.c

APP ?= arduino
ifeq ($(APP),arduino)
  APP_SRCS := src/app/arduino/arduino_app.c src/library/samba/samba.c
  TARGET_INC += -Isrc/library/blhex -Isrc/library/hexparse
else ifeq ($(APP),blhex)
  APP_SRCS := src/app/blhex/blhex_app.c src/library/blhex/blhex.c src/library/hexparse/hexparse.c
  TARGET_INC += -Isrc/library/blhex -Isrc/library/hexparse
else ifeq ($(APP),usb-dfu)
  APP_SRCS := src/app/usb_dfu/usb_dfu_app.c \
              src/library/usb/usb_device.c src/library/usb/dfu.c \
              src/samd21/driver/usb/driver_usb_samd21.c
  TARGET_INC += -Isrc/library/usb -Isrc/samd20/driver/port
else ifeq ($(APP),usb-uf2)
  APP_SRCS := src/app/usb_uf2/usb_uf2_app.c \
              src/library/usb/usb_device.c src/library/usb/uf2.c src/library/usb/uf2_msc.c \
              src/samd21/driver/usb/driver_usb_samd21.c
  TARGET_INC += -Isrc/library/usb -Isrc/samd20/driver/port
else ifeq ($(APP),usb-hid)
  APP_SRCS := src/app/usb_hid/usb_hid_app.c \
              src/library/usb/usb_device.c src/library/usb/hid.c \
              src/samd21/driver/usb/driver_usb_samd21.c
  TARGET_INC += -Isrc/library/usb -Isrc/samd20/driver/port
else ifeq ($(APP),xmodem)
  APP_SRCS := src/app/xmodem/xmodem_app.c src/library/xmodem/xmodem.c src/library/crc/crc.c
  TARGET_INC += -Isrc/library/xmodem -Isrc/library/crc
else ifeq ($(APP),modbus)
  APP_SRCS := src/app/modbus/modbus_app.c src/library/modbus/modbus.c
  TARGET_INC += -Isrc/library/modbus
else ifeq ($(APP),xcp)
  APP_SRCS := src/app/xcp/xcp_app.c src/library/xcp/xcp.c
  TARGET_INC += -Isrc/library/xcp
else ifeq ($(APP),mcuboot)
  APP_SRCS := src/app/mcuboot/mcuboot_app.c src/library/mcuboot/mcuboot.c
  TARGET_INC += -Isrc/library/mcuboot
else
  $(error Unknown APP '$(APP)' — use arduino, blhex, usb-dfu, usb-uf2, usb-hid, xmodem, modbus, xcp or mcuboot)
endif

TARGET_SRCS := $(PORT_SRCS) $(APP_SRCS)

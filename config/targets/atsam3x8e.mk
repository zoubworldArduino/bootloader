# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Per-target build — SAM3X8E (Arduino Due). Cortex-M3, EEFC flash, dedicated UART.
# Same arm-none-eabi-gcc toolchain as the SAMD ports; different core + peripherals.

CROSS      := arm-none-eabi-
MCPU       := -mcpu=cortex-m3 -mthumb
CPU_DEF    := -D__SAM3X8E__
LINKER     := src/linker/sam3x8e_bootzone.ld

TARGET_INC := \
  -Isrc/sam3x/cmsis \
  -Iconfig/targets/atsam3x8e \
  -Isrc/sam3x/driver/uart \
  -Isrc/sam3x/driver/efc

PORT_SRCS := \
  src/sam3x/startup_sam3x.c \
  src/sam3x/hal_sam3x.c \
  src/sam3x/app_transport_sam3x.c \
  src/sam3x/driver/uart/driver_uart_sam3x.c \
  src/sam3x/driver/efc/driver_efc_sam3x.c

APP ?= blhex
ifeq ($(APP),blhex)
  APP_SRCS := src/app/blhex/blhex_app.c src/library/blhex/blhex.c src/library/hexparse/hexparse.c
  TARGET_INC += -Isrc/library/blhex -Isrc/library/hexparse
else ifeq ($(APP),arduino)
  APP_SRCS := src/app/arduino/arduino_app.c src/library/samba/samba.c
else ifeq ($(APP),usb-dfu)
  APP_SRCS := src/app/usb_dfu/usb_dfu_app.c \
              src/library/usb/usb_device.c src/library/usb/dfu.c \
              src/sam3x/driver/usb/driver_usb_sam3x.c
  TARGET_INC += -Isrc/library/usb
else ifeq ($(APP),usb-uf2)
  APP_SRCS := src/app/usb_uf2/usb_uf2_app.c \
              src/library/usb/usb_device.c src/library/usb/uf2.c src/library/usb/uf2_msc.c \
              src/sam3x/driver/usb/driver_usb_sam3x.c
  TARGET_INC += -Isrc/library/usb
else ifeq ($(APP),usb-hid)
  APP_SRCS := src/app/usb_hid/usb_hid_app.c \
              src/library/usb/usb_device.c src/library/usb/hid.c \
              src/sam3x/driver/usb/driver_usb_sam3x.c
  TARGET_INC += -Isrc/library/usb
else
  $(error Unknown APP '$(APP)' — use blhex, arduino, usb-dfu, usb-uf2 or usb-hid)
endif

TARGET_SRCS := $(PORT_SRCS) $(APP_SRCS)

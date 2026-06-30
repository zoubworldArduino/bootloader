# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Per-target build — ATSAME53J20A (Cortex-M4F, 1 MB flash / 256 KB RAM). EXACT
# SIBLING of the SAME51J20A: same SERCOM0..5, same NVMCTRL U2409 (8 KB block erase /
# 512 B page write), same PORT (U2210), same GCLK PCHCTRL / MCLK clocking and same
# 48 MHz DFLL reset clock. The two families differ only in peripherals the bootloader
# never touches (SAME51 has CAN0/CAN1; SAME53 swaps them for Ethernet GMAC + SDHC1).
# So it REUSES the SAME51 clock + U2409 NVMCTRL + SERCOM drivers and the SAMD PORT
# driver verbatim, the M3/M4 startup, and the SAMD app_transport binding. The vendored
# SAME53 CMSIS device headers re-include the register-identical SAME51 headers
# (-Isrc/same51/cmsis). CMSIS-5 core (Cortex-M4) via cmsis/core5.

CROSS      := arm-none-eabi-
MCPU       := -mcpu=cortex-m4 -mthumb
CPU_DEF    := -D__SAME53J20A__
LINKER     := src/linker/same53j20a_bootzone.ld
CMSIS_CORE := cmsis/core5

TARGET_INC := \
  -Isrc/same53/cmsis \
  -Isrc/same51/cmsis \
  -Iconfig/targets/atsame53j20a \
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

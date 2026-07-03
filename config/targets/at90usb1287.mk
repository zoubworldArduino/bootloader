# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Per-target build — AT90USB1287 (Microchip/Atmel AVR 8-bit, USB device, 128 KB).
# Reuses the ATmega328P AVR port (startup / hal / transport binding) and the
# ATmega2560 FAR flash driver (128 KB > 64 KB → RAMPZ). Chip-specific: USART1
# (this MCU has no USART0) and the PORTD status LED.

CROSS      := avr-
MCPU       := -mmcu=at90usb1287
CPU_DEF    := -DF_CPU=16000000UL
SPECS      :=
LDEXTRA    := -Wl,--section-start=.text=0x1E000   # 8 KB boot section (BOOTSZ=00)

TARGET_INC := \
  -Iconfig/targets/at90usb1287 \
  -Isrc/atmega328p/driver/usart \
  -Isrc/atmega328p/driver/flash \
  -Isrc/atmega328p/driver/gpio

# Reuse 328P entry/hal/transport-binding + 2560 FAR flash; swap in USART1 + PORTD LED.
PORT_SRCS := \
  src/atmega328p/startup_avr.c \
  src/atmega328p/hal_avr.c \
  src/atmega328p/app_transport_avr.c \
  src/at90usb1287/driver/usart/driver_usart1_avr.c \
  src/at90usb1287/driver/gpio/driver_gpio_avr_portd.c \
  src/atmega2560/driver/flash/driver_flash_spm_far.c

APP ?= blhex
ifeq ($(APP),blhex)
  APP_SRCS := src/app/blhex/blhex_app.c src/library/blhex/blhex.c src/library/hexparse/hexparse.c
  TARGET_INC += -Isrc/library/blhex -Isrc/library/hexparse
else ifeq ($(APP),arduino)
  APP_SRCS := src/app/arduino/arduino_app.c src/library/samba/samba.c
else ifeq ($(APP),usb-dfu)
  # AVR USB device-controller driver (UENUM/FIFO IP) + MCU-independent DFU stack.
  APP_SRCS := src/app/usb_dfu/usb_dfu_app.c \
              src/library/usb/usb_device.c src/library/usb/dfu.c \
              src/at90usb1287/driver/usb/driver_usb_at90usb.c
  TARGET_INC += -Isrc/library/usb
else ifeq ($(APP),usb-hid)
  APP_SRCS := src/app/usb_hid/usb_hid_app.c \
              src/library/usb/usb_device.c src/library/usb/hid.c \
              src/at90usb1287/driver/usb/driver_usb_at90usb.c
  TARGET_INC += -Isrc/library/usb
else ifeq ($(APP),usb-uf2)
  APP_SRCS := src/app/usb_uf2/usb_uf2_app.c \
              src/library/usb/usb_device.c src/library/usb/uf2.c src/library/usb/uf2_msc.c \
              src/at90usb1287/driver/usb/driver_usb_at90usb.c
  TARGET_INC += -Isrc/library/usb
else
  $(error Unknown APP '$(APP)' — use blhex, arduino, usb-dfu, usb-hid or usb-uf2)
endif

TARGET_SRCS := $(PORT_SRCS) $(APP_SRCS)

# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Per-target build — ATmega2560 (Arduino Mega). Reuses the ATmega328P AVR port
# (USART0 / GPIO / HAL / entry); only the flash driver differs (FAR addressing).

CROSS      := avr-
MCPU       := -mmcu=atmega2560
CPU_DEF    := -DF_CPU=16000000UL
SPECS      :=
LDEXTRA    := -Wl,--section-start=.text=0x3E000   # 8 KB boot section

TARGET_INC := \
  -Iconfig/targets/atmega2560 \
  -Isrc/atmega328p/driver/usart \
  -Isrc/atmega328p/driver/flash \
  -Isrc/atmega328p/driver/gpio

# Reuse the 328P port files; swap in the FAR flash driver for 256 KB flash.
PORT_SRCS := \
  src/atmega328p/startup_avr.c \
  src/atmega328p/hal_avr.c \
  src/atmega328p/app_transport_avr.c \
  src/atmega328p/driver/usart/driver_usart_avr.c \
  src/atmega328p/driver/gpio/driver_gpio_avr.c \
  src/atmega2560/driver/flash/driver_flash_spm_far.c

APP ?= blhex
ifeq ($(APP),blhex)
  APP_SRCS := src/app/blhex/blhex_app.c src/library/blhex/blhex.c src/library/hexparse/hexparse.c
  TARGET_INC += -Isrc/library/blhex -Isrc/library/hexparse
else ifeq ($(APP),arduino)
  APP_SRCS := src/app/arduino/arduino_app.c src/library/samba/samba.c
else
  $(error Unknown APP '$(APP)' — use blhex or arduino)
endif

TARGET_SRCS := $(PORT_SRCS) $(APP_SRCS)

# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Per-target build — ATmega328P (Arduino Uno). DIFFERENT ISA: 8-bit AVR, avr-gcc,
# no linker script / no nano.specs; bootloader placed in the boot section.

CROSS      := avr-
MCPU       := -mmcu=atmega328p
CPU_DEF    := -DF_CPU=16000000UL
SPECS      :=                                   # AVR: no --specs
LDEXTRA    := -Wl,--section-start=.text=0x7000  # boot section (4 KB)

TARGET_INC := \
  -Iconfig/targets/atmega328p \
  -Isrc/atmega328p/driver/usart \
  -Isrc/atmega328p/driver/flash \
  -Isrc/atmega328p/driver/gpio

# CPU port (8-bit AVR): drivers + hal + transport binding + entry.
PORT_SRCS := \
  src/atmega328p/startup_avr.c \
  src/atmega328p/hal_avr.c \
  src/atmega328p/app_transport_avr.c \
  src/atmega328p/driver/usart/driver_usart_avr.c \
  src/atmega328p/driver/flash/driver_flash_spm.c \
  src/atmega328p/driver/gpio/driver_gpio_avr.c

APP ?= blhex
ifeq ($(APP),blhex)
  APP_SRCS := src/app/blhex/blhex_app.c src/library/blhex/blhex.c src/library/hexparse/hexparse.c
  TARGET_INC += -Isrc/library/blhex -Isrc/library/hexparse
else ifeq ($(APP),arduino)
  APP_SRCS := src/app/arduino/arduino_app.c src/library/samba/samba.c
else ifeq ($(APP),stk500)
  APP_SRCS := src/app/stk500/stk500_app.c src/library/stk500/stk500.c
  TARGET_INC += -Isrc/library/stk500
else
  $(error Unknown APP '$(APP)' — use blhex, arduino or stk500)
endif

TARGET_SRCS := $(PORT_SRCS) $(APP_SRCS)

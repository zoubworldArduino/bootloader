# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Shared build fragment for the classic-AVR TQFP/QFN-64-3 pin-compatible group
# (AT90CAN32/64/128, ATmega64(A)/128(A)/1281/2561). All reuse the existing AVR
# drivers VERBATIM: src/atmega328p/{startup,hal,app_transport,driver/usart,
# driver/gpio} + a flash driver picked by size — the FAR/RAMPZ SPM driver
# (src/atmega2560) for >64 KB parts, the plain SPM driver (src/atmega328p) for
# <=64 KB. A device .mk only sets:
#
#   CLASSIC_PART  := <part>     e.g. atmega128      (drives -mmcu and config dir)
#   CLASSIC_BOOT  := 0x<addr>   BOOT section start (--section-start=.text=)
#   CLASSIC_FAR   := 1 | 0      1 for >64 KB flash (FAR/RAMPZ), else 0
#
# F_CPU = 16 MHz (typical board crystal). -mrelax keeps small-boot parts in budget.

CROSS      := avr-
MCPU       := -mmcu=$(CLASSIC_PART)
CLASSIC_FCPU ?= 16000000UL
CPU_DEF    := -DF_CPU=$(CLASSIC_FCPU) -mrelax
SPECS      :=
LDEXTRA    := -Wl,--section-start=.text=$(CLASSIC_BOOT) -mrelax

TARGET_INC := \
  -Iconfig/targets/$(CLASSIC_PART) \
  -Isrc/atmega328p/driver/usart \
  -Isrc/atmega328p/driver/flash \
  -Isrc/atmega328p/driver/gpio

ifeq ($(CLASSIC_FAR),1)
  FLASH_SRC := src/atmega2560/driver/flash/driver_flash_spm_far.c
else
  FLASH_SRC := src/atmega328p/driver/flash/driver_flash_spm.c
endif

PORT_SRCS := \
  src/atmega328p/startup_avr.c \
  src/atmega328p/hal_avr.c \
  src/atmega328p/app_transport_avr.c \
  src/atmega328p/driver/usart/driver_usart_avr.c \
  src/atmega328p/driver/gpio/driver_gpio_avr.c \
  $(FLASH_SRC)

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

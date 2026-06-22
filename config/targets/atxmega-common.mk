# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Shared build fragment for the ATxmega TQFP/QFN-64-1 pin-compatible group (20
# devices). Every device reuses the SAME single family port under src/atxmega/
# (NVM flash controller / USARTC0 / PORT LED / hal / transport / entry). A device
# .mk only sets three things, then includes this file:
#
#   XMEGA_PART  := <part>      e.g. atxmega128a3u   (drives -mmcu and config dir)
#   XMEGA_BOOT  := 0x<addr>    BOOT section start (avr-libc BOOT_SECTION_START)
#   (optional)  the device config.h lives in config/targets/$(XMEGA_PART)/
#
# Notes:
#   * F_CPU = 2 MHz (internal RC at reset) for the whole group — kept simple, no
#     PLL/32 MHz switch; USARTC0 BSEL is computed from it.
#   * -mrelax (compile + link) turns call/jmp into rcall/rjmp; needed so the 32/64 KB
#     parts (4 KB BOOT section) stay within budget, harmless on the larger ones.
#   * No --specs and no linker script: avr-libc's crt + the -mmcu device specs do
#     vectors/stack/.data/.bss; --section-start places the bootloader in BOOT.

CROSS      := avr-
MCPU       := -mmcu=$(XMEGA_PART)
CPU_DEF    := -DF_CPU=2000000UL -mrelax
SPECS      :=
LDEXTRA    := -Wl,--section-start=.text=$(XMEGA_BOOT) -mrelax

TARGET_INC := \
  -Iconfig/targets/$(XMEGA_PART) \
  -Isrc/atxmega/driver/usart \
  -Isrc/atxmega/driver/flash \
  -Isrc/atxmega/driver/gpio

PORT_SRCS := \
  src/atxmega/startup_xmega.c \
  src/atxmega/hal_xmega.c \
  src/atxmega/app_transport_xmega.c \
  src/atxmega/driver/usart/driver_usart_xmega.c \
  src/atxmega/driver/flash/driver_flash_nvm.c \
  src/atxmega/driver/gpio/driver_gpio_xmega.c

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

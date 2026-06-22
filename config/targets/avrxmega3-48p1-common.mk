# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Shared build fragment for the modern-AVR QFP/QFN-48-1 pin-compatible group (13
# devices): megaAVR-0 (ATmega809/1609/3209/4809) + AVR Dx (AVR32/64/128 DA/DB 48,
# incl. the DA48S secure variants). All share the avrxmega3 core (Harvard 8-bit,
# NVMCTRL self-program, mapped flash window) — the SAME family port under
# src/avr_mega0/ plus the USART/startup/app-transport drivers REUSED VERBATIM from
# the AVR32DU32 port (src/avr_du/). A device .mk only sets:
#
#   AVRX_PART  := <part>     config dir + default -mmcu  (e.g. atmega4809 / avr128da48)
#   AVRX_FLASH := mega0 | dx  picks the NVMCTRL command variant:
#                  mega0 -> PAGEERASE/PAGEWRITE, FBUSY,  page 128 B  (ATmega x809)
#                  dx    -> FLPER/FLWR, FLBUSY/EEBUSY, FLMAP, page 512 B (AVR Dx)
#   AVRX_MMCU  := <mmcu>     (optional) override -mmcu when avr-gcc ships no device
#                  specs/crt for the part — e.g. the "...DA48S" secure variants share
#                  IP with the non-secure die, so they build with -mmcu=<non-S>.
#
# Per-device flash size / boot-region base / LED / baud live in
# config/targets/$(AVRX_PART)/config.h. F_CPU = 4 MHz (internal RC at reset, /1).
# avr-gcc >= 12 needed for these device specs (avr-gcc 15.1 verified).
# No --specs, no linker script: avr-libc crt + -mmcu device specs do vectors/stack/
# .data/.bss; the boot region sits at the bottom of flash (0x0), app above it.

AVRX_MMCU  ?= $(AVRX_PART)
CROSS      := avr-
MCPU       := -mmcu=$(AVRX_MMCU)
CPU_DEF    := -DF_CPU=4000000UL
SPECS      :=
LDEXTRA    :=

ifeq ($(AVRX_FLASH),mega0)
  FLASH_SRC := src/avr_mega0/driver/flash/driver_flash_nvmctrl_mega0.c
else ifeq ($(AVRX_FLASH),dx)
  FLASH_SRC := src/avr_mega0/driver/flash/driver_flash_nvmctrl_dx.c
else
  $(error AVRX_FLASH must be 'mega0' or 'dx' (got '$(AVRX_FLASH)'))
endif

TARGET_INC := \
  -Iconfig/targets/$(AVRX_PART) \
  -Isrc/avr_mega0/driver/flash \
  -Isrc/avr_du/driver/usart

PORT_SRCS := \
  src/avr_du/startup_avr32du32.c \
  src/avr_mega0/hal_avrxmega3.c \
  src/avr_du/app_transport_avrdx.c \
  src/avr_du/driver/usart/driver_usart_avrdx.c \
  $(FLASH_SRC)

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

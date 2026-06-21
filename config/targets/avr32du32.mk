# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Per-target build — AVR32DU32 (modern AVR "Dx" core, AVRxt, USB-capable, 8-bit AVR).
# Different flash IP from the classic ATmega: NVMCTRL (not SPM), modern USART/PORT.
# avr-libc 7.3.0 predates this part, so we build against the generic architecture
# (-mmcu=avrxmega3) and pull in a vendored device header via a shim (src/avr_du/regs).
# STATUS: all objects COMPILE clean (registers validated under avrxmega3), but the
# final link needs avr-gcc >= 12 with AVR32DU32 device support (crt + linker). With
# 7.3.0 there is no device crt, so the image links empty (~16 B). Full build = TODO
# on a newer avr-gcc; the C is verified at compile level.

CROSS      := avr-
MCPU       := -mmcu=avrxmega3
CPU_DEF    := -D__AVR32DU32__ -DF_CPU=4000000UL
SPECS      :=                                   # AVR: no --specs
LDEXTRA    :=                                   # boot region is at flash bottom (0x0)

TARGET_INC := \
  -Iconfig/targets/avr32du32 \
  -Isrc/avr_du/regs \
  -Isrc/avr_du/driver/usart \
  -Isrc/avr_du/driver/flash

PORT_SRCS := \
  src/avr_du/startup_avr32du32.c \
  src/avr_du/hal_avr32du32.c \
  src/avr_du/app_transport_avrdx.c \
  src/avr_du/driver/usart/driver_usart_avrdx.c \
  src/avr_du/driver/flash/driver_flash_nvmctrl_dx.c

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

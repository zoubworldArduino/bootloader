# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Per-target build — AVR32DU32 (modern AVR "Dx" core, AVRxt, USB-capable, 8-bit AVR).
# Different flash IP from the classic ATmega: NVMCTRL (not SPM), modern USART/PORT.
# Built with the modern avr-gcc 15.1.0 (avr8-gnu-toolchain 4.0.0) — the SAME compiler
# used by the avrxmega3 48p-1 group; put its bin/ on PATH so `avr-gcc` resolves to it
# (system avr-gcc 7.3.0 predates this part and links empty). Code stays on the vendored
# device-header shim (src/avr_du/regs) selected by -D__AVR32DU32__.
#
# Device-name fallback: avr-gcc 15.1.0 KNOWS -mmcu=avr32du32 (defines __AVR_AVR32DU32__)
# but this toolchain ships NO crt/linker specs for the DU family (crtavr32du32.o absent),
# and the generic -mmcu=avrxmega3 has no crt at all (image links empty, ~16 B). So, like
# the 48p-1 "...DA48S" parts, we link against the closest crt-available proxy that shares
# the IP and memory map: avr32da32 (32 KB flash / 4 KB SRAM, same Dx avrxmega3 core +
# NVMCTRL). Same vectors/stack/.data/.bss init; boot region at flash bottom (0x0).

CROSS      := avr-
MCPU       := -mmcu=avr32da32           # crt proxy for AVR32DU32 (no DU specs in avr-gcc)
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

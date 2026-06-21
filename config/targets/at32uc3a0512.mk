# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Per-target build — AT32UC3A0512 (AVR32 UC3A). 4th ISA: AVR32.
# Built with the Atmel AVR32 GNU Toolchain 3.4.2 (avr32-gcc 4.4.7). That toolchain has
# no AVR32 ASF/device headers, so the port uses the hand-written src/at32uc3/uc3_regs.h.
# Put avr32-gcc on PATH before building:
#   export PATH=/home/pierre/avr32/install-3.4.2/bin:$PATH
#   make TARGET=at32uc3a0512 APP=blhex

CROSS      := avr32-
MCPU       := -mpart=uc3a0512
CPU_DEF    :=
SPECS      :=                 # newlib via crt0; no --specs=nano/nosys (those are ARM)
CSTD       := gnu99           # avr32-gcc 4.4.7 predates C11 (no -std=gnu11)
LDEXTRA    :=                 # use avr32 crt0 + default linker (provides _start/main/stack)

TARGET_INC := \
  -Isrc/at32uc3 \
  -Iconfig/targets/at32uc3a0512 \
  -Isrc/at32uc3/driver/usart \
  -Isrc/at32uc3/driver/flashc \
  -Isrc/at32uc3/driver/gpio

PORT_SRCS := \
  src/at32uc3/startup_uc3.c \
  src/at32uc3/hal_uc3.c \
  src/at32uc3/app_transport_uc3.c \
  src/at32uc3/driver/usart/driver_usart_uc3.c \
  src/at32uc3/driver/flashc/driver_flashc_uc3.c \
  src/at32uc3/driver/gpio/driver_gpio_uc3.c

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

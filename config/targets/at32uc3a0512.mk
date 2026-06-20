# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Per-target build — AT32UC3A0512 (AVR32 UC3A). 4th ISA: AVR32.
# ⚠️ Needs the Atmel AVR32 GNU toolchain (avr32-gcc) + AVR32 ASF headers, neither of
# which is installed here → NOT part of the build sweep. See src/at32uc3/README.md.

CROSS      := avr32-
MCPU       := -mpart=uc3a0512
CPU_DEF    :=
SPECS      :=
LDEXTRA    :=                 # use avr32 crt0 + default linker (provides main/stack)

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
else
  $(error UC3 demo uses APP=blhex)
endif

TARGET_SRCS := $(PORT_SRCS) $(APP_SRCS)

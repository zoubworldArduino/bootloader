# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
# at90can128 — classic-AVR TQFP/QFN-64-3 pin-compatible group. Reuses the atmega328p/2560
# drivers; see config/targets/avr-classic64-common.mk.
CLASSIC_PART := at90can128
CLASSIC_BOOT := 0x1E000
CLASSIC_FAR  := 1
include config/targets/avr-classic64-common.mk

# Transport selection (TRANSPORT=usart|can). USART0 is the default (shared AVR
# binding). CAN swaps in the AT90CAN-specific binding plus the native Atmel CAN
# module driver (NOT Bosch M_CAN); the USART build is unaffected.
ifeq ($(TRANSPORT),can)
  CPU_DEF  += -DBL_TRANSPORT_CAN
  PORT_SRCS := $(filter-out src/atmega328p/app_transport_avr.c,$(PORT_SRCS)) \
               src/at90can128/app_transport_at90can.c \
               src/at90can128/driver/can/driver_can_at90can.c
  TARGET_INC  += -Isrc/at90can128/driver/can
  TARGET_SRCS := $(PORT_SRCS) $(APP_SRCS)
endif

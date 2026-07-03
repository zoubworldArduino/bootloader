# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Per-target build — ATSAMC21G18A (Cortex-M0+, CAN, 5 V). Reuses the SAMD NVMCTRL/
# PORT/startup + the shared SAMD transport binding; SERCOM + clock are SAMC21-specific
# (newer-gen OSCCTRL/MCLK/GCLK-PCHCTRL).

CROSS      := arm-none-eabi-
MCPU       := -mcpu=cortex-m0plus -mthumb
CPU_DEF    := -D__SAMC21G18A__
LINKER     := src/linker/samc21g18a_bootzone.ld

TARGET_INC := \
  -Isrc/samc21/cmsis \
  -Iconfig/targets/atsamc21g18a \
  -Isrc/samd20/driver/port \
  -Isrc/samd20/driver/nvmctrl \
  -Isrc/samc21/driver/clock \
  -Isrc/samc21/driver/can \
  -Isrc/samc21/driver/lin \
  -Isrc/samd21/driver/sercom

PORT_SRCS := \
  src/samd20/startup/startup_samd20.c \
  src/samc21/hal_samc21.c \
  src/samd20/app_transport_samd.c \
  src/samd20/driver/port/driver_port_U2210.c \
  src/samd20/driver/nvmctrl/driver_nvmctrl_U2207.c \
  src/samc21/driver/clock/driver_clock_samc21.c \
  src/samc21/driver/sercom/driver_sercom_samc21.c

# Transport selection (TRANSPORT=usart|can|canfd|lin). USART (SERCOM) is built in;
# CAN/CANFD add the M_CAN driver (same source; canfd sets FDOE/BRSE + 64-byte
# frames); LIN adds the SERCOM LIN-master driver. Each defines its BL_TRANSPORT_*
# macro to switch the shared transport binding.
TRANSPORT ?= usart
ifeq ($(TRANSPORT),can)
  CPU_DEF  += -DBL_TRANSPORT_CAN
  PORT_SRCS += src/samc21/driver/can/driver_mcan_samc21.c
else ifeq ($(TRANSPORT),canfd)
  CPU_DEF  += -DBL_TRANSPORT_CANFD
  PORT_SRCS += src/samc21/driver/can/driver_mcan_samc21.c
else ifeq ($(TRANSPORT),lin)
  CPU_DEF  += -DBL_TRANSPORT_LIN
  PORT_SRCS += src/samc21/driver/lin/driver_lin_samc21.c
endif

APP ?= blhex
ifeq ($(APP),blhex)
  APP_SRCS := src/app/blhex/blhex_app.c src/library/blhex/blhex.c src/library/hexparse/hexparse.c
  TARGET_INC += -Isrc/library/blhex -Isrc/library/hexparse
else ifeq ($(APP),arduino)
  APP_SRCS := src/app/arduino/arduino_app.c src/library/samba/samba.c
  TARGET_INC += -Isrc/library/blhex -Isrc/library/hexparse
else ifeq ($(APP),canopen)
  APP_SRCS := src/app/canopen/canopen_app.c src/library/canopen/canopen.c
  TARGET_INC += -Isrc/library/canopen
else ifeq ($(APP),uds)
  ifneq ($(TRANSPORT),can)
    $(error APP=uds requires TRANSPORT=can)
  endif
  APP_SRCS := src/app/uds/uds_app.c src/library/uds/uds.c src/library/isotp/isotp.c
  TARGET_INC += -Isrc/library/uds -Isrc/library/isotp
else
  $(error Unknown APP '$(APP)' — use blhex, arduino, canopen or uds)
endif

TARGET_SRCS := $(PORT_SRCS) $(APP_SRCS)

# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Per-target build — PIC32CX1025SG61128 (Microchip, Cortex-M4F / ARMv7E-M, 128-pin).
# Same die as the 100-pin SG61100 ("1025"): identical Cortex-M4F core, SAME54-gen
# SERCOM + U2409 block-erase NVMCTRL + PORT/GCLK/MCLK IP, 1 MB flash / 256 KB SRAM.
# Reuses the SAME src/pic32cx FLAT drivers + regs header verbatim; only the CPU_DEF,
# linker and config.h (package) differ. ARM flags match atsame54p20a.mk
# (-mcpu=cortex-m4, soft-float ABI). REAL DFP-sourced bases/memory map (SG61 DFP).

CROSS      := arm-none-eabi-
MCPU       := -mcpu=cortex-m4 -mthumb
CPU_DEF    := -D__PIC32CX1025SG61128__
LINKER     := src/linker/pic32cx1025sg61128_bootzone.ld
CMSIS_CORE := cmsis/core5        # core_cm4.h (ARMv7E-M) lives in CMSIS-5

TARGET_INC := \
  -Isrc/pic32cx/cmsis \
  -Iconfig/targets/pic32cx1025sg61128 \
  -Isrc/pic32cx/driver/port \
  -Isrc/pic32cx/driver/nvmctrl \
  -Isrc/pic32cx/driver/clock \
  -Isrc/pic32cx/driver/sercom

# CPU port: shared FLAT PIC32CX drivers (same as SG61100) + PIC32CX transport binding.
PORT_SRCS := \
  src/pic32cx/startup_pic32cx.c \
  src/pic32cx/hal_pic32cx.c \
  src/pic32cx/app_transport_pic32cx.c \
  src/pic32cx/driver/port/driver_port_pic32cx.c \
  src/pic32cx/driver/nvmctrl/driver_nvmctrl_pic32cx.c \
  src/pic32cx/driver/clock/driver_clock_pic32cx.c \
  src/pic32cx/driver/sercom/driver_sercom_pic32cx.c

APP ?= blhex
ifeq ($(APP),blhex)
  APP_SRCS := src/app/blhex/blhex_app.c src/library/blhex/blhex.c src/library/hexparse/hexparse.c
  TARGET_INC += -Isrc/library/blhex -Isrc/library/hexparse
else ifeq ($(APP),arduino)
  APP_SRCS := src/app/arduino/arduino_app.c src/library/samba/samba.c
  TARGET_INC += -Isrc/library/blhex -Isrc/library/hexparse
else
  $(error Unknown APP '$(APP)' — use blhex or arduino)
endif

TARGET_SRCS := $(PORT_SRCS) $(APP_SRCS)

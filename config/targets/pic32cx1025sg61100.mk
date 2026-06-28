# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Per-target build — PIC32CX1025SG61100 (Microchip, Cortex-M4F / ARMv7E-M, 100-pin).
# The PIC32CX-SG is the Cortex-M4F sibling of the (Cortex-M33) PIC32CK/PIC32CZ ports:
# SAME54-generation SERCOM + U2409-style block-erase NVMCTRL (8 KB block / 512 B page)
# + PORT (U2210) / GCLK PCHCTRL / MCLK clocking + 48 MHz DFLL reset clock. ARM flags
# match atsame54p20a.mk (same M4F core + SERCOM/NVMCTRL generation): -mcpu=cortex-m4,
# soft-float ABI (the bootloader does not use the FPU, links clean). core_cm4.h lives
# in the CMSIS-5 'core5' tree.
#
# Unlike the PIC32CZ/PIC32CK ports, the official Microchip PIC32CX-SG61_DFP IS
# installed, so the device header (src/pic32cx/cmsis/pic32cx_sg_regs.h) carries REAL
# base addresses, memory map and register offsets read from the DFP (atdf + CMSIS
# component/instance headers). 1 MB flash @ 0x0, 256 KB SRAM @ 0x20000000.

CROSS      := arm-none-eabi-
MCPU       := -mcpu=cortex-m4 -mthumb
CPU_DEF    := -D__PIC32CX1025SG61100__
LINKER     := src/linker/pic32cx1025sg61100_bootzone.ld
CMSIS_CORE := cmsis/core5        # core_cm4.h (ARMv7E-M) lives in CMSIS-5

TARGET_INC := \
  -Isrc/pic32cx/cmsis \
  -Iconfig/targets/pic32cx1025sg61100 \
  -Isrc/pic32cx/driver/port \
  -Isrc/pic32cx/driver/nvmctrl \
  -Isrc/pic32cx/driver/clock \
  -Isrc/pic32cx/driver/sercom

# CPU port: hand-written FLAT PIC32CX drivers (startup/port/nvmctrl/clock/sercom) +
# the PIC32CX transport binding. All flat-register, M4F core.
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

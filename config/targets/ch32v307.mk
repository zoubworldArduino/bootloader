# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Per-target build — CH32V307 (WCH, RISC-V RV32 Qingke V4F). 3rd RISC-V VENDOR
# (after GigaDevice and Espressif), proving the architecture spans RISC-V vendors.
# riscv64-unknown-elf-gcc (rv32 multilib), bare-metal (-nostdlib, our own _start).
# The Qingke V4F core is RV32IMAFC, but the bootloader needs no float: we build for
# the guaranteed rv32imac/ilp32 multilib (same as GD32VF103) — soft on the I/M/A/C
# base — so the build is portable across riscv toolchains lacking the ilp32f multilib.
CROSS      := riscv64-unknown-elf-
MCPU       := -march=rv32imac -mabi=ilp32
CPU_DEF    := -D__CH32V307__
LINKER     := src/linker/ch32v307_bootzone.ld
SPECS      :=
LDEXTRA    := -T$(LINKER) -nostartfiles -nostdlib
TARGET_INC := -Isrc/ch32v307 -Isrc/ch32v307/regs -Iconfig/targets/ch32v307 \
  -Isrc/ch32v307/driver/usart -Isrc/ch32v307/driver/flash
PORT_SRCS := \
  src/ch32v307/startup_riscv.S \
  src/ch32v307/hal_ch32.c \
  src/ch32v307/app_transport_ch32.c \
  src/ch32v307/driver/usart/driver_usart_ch32.c \
  src/ch32v307/driver/flash/driver_flash_ch32.c
APP ?= blhex
ifeq ($(APP),blhex)
  APP_SRCS := src/app/blhex/blhex_app.c src/library/blhex/blhex.c src/library/hexparse/hexparse.c
  TARGET_INC += -Isrc/library/blhex -Isrc/library/hexparse
else ifeq ($(APP),arduino)
  APP_SRCS := src/app/arduino/arduino_app.c src/library/samba/samba.c
else
  $(error Unknown APP '$(APP)')
endif
TARGET_SRCS := $(PORT_SRCS) $(APP_SRCS)

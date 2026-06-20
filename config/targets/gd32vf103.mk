# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Per-target build — GD32VF103 (RISC-V RV32IMAC, Bumblebee/Nuclei). 5th ISA.
# riscv64-unknown-elf-gcc (rv32 multilib), bare-metal (-nostdlib, our own _start).
CROSS      := riscv64-unknown-elf-
MCPU       := -march=rv32imac -mabi=ilp32
CPU_DEF    :=
LINKER     := src/linker/gd32vf103.ld
SPECS      :=
LDEXTRA    := -T$(LINKER) -nostartfiles -nostdlib
TARGET_INC := -Isrc/gd32vf103 -Iconfig/targets/gd32vf103 \
  -Isrc/gd32vf103/driver/usart -Isrc/gd32vf103/driver/fmc
PORT_SRCS := \
  src/gd32vf103/startup_riscv.S \
  src/gd32vf103/hal_gd32.c \
  src/gd32vf103/app_transport_gd32.c \
  src/gd32vf103/driver/usart/driver_usart_gd32.c \
  src/gd32vf103/driver/fmc/driver_fmc_gd32.c
APP ?= blhex
ifeq ($(APP),blhex)
  APP_SRCS := src/app/blhex/blhex_app.c src/library/blhex/blhex.c src/library/hexparse/hexparse.c
  TARGET_INC += -Isrc/library/blhex -Isrc/library/hexparse
else
  $(error GD32 demo uses APP=blhex)
endif
TARGET_SRCS := $(PORT_SRCS) $(APP_SRCS)

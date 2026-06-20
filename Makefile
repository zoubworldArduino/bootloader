# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Generic bootloader build. One CPU per binary, selected by TARGET.
#   make TARGET=atsamd20j18            # release build (-Os, silent)
#   make TARGET=atsamd20j18 DEBUG=1    # debug+verbose build
#   make TARGET=atsamd20j18 size|clean

TARGET ?= atsamd20j18
include config/targets/$(TARGET).mk

CC      := $(CROSS)gcc
OBJCOPY := $(CROSS)objcopy
SIZE    := $(CROSS)size

BUILD   := build/$(TARGET)
ELF     := $(BUILD)/bootloader.elf
HEX     := $(BUILD)/bootloader.hex
BIN     := $(BUILD)/bootloader.bin

# Architecture-agnostic core + protocol library shared by every target.
COMMON_SRCS := \
  src/core/transport.c \
  src/core/bl_protocol.c \
  src/library/crc/crc.c

SRCS := $(COMMON_SRCS) $(TARGET_SRCS)
OBJS := $(patsubst %.c,$(BUILD)/%.o,$(SRCS))

INC := -Iinclude -Icmsis/core $(TARGET_INC) -Isrc/library/crc -Isrc/library/samba

CFLAGS := $(MCPU) $(CPU_DEF) $(INC) -std=gnu11 -Wall -Wextra \
          -ffunction-sections -fdata-sections -fno-common
ifeq ($(DEBUG),1)
  CFLAGS += -Og -g -DBL_DEBUG -DBL_VERBOSE
else
  CFLAGS += -Os
endif

LDFLAGS := $(MCPU) -T$(LINKER) -nostartfiles -Wl,--gc-sections \
           -Wl,-Map=$(BUILD)/bootloader.map --specs=nano.specs --specs=nosys.specs

.PHONY: all size clean test
all: $(HEX) $(BIN) size

# Host unit tests (arch-agnostic core + protocol, mock HAL). No cross toolchain.
HOST_CC ?= gcc
test:
	@mkdir -p build/host
	$(HOST_CC) -std=gnu11 -Wall -Wextra -Iinclude -Isrc/library/crc -Isrc/library/samba \
	  src/library/crc/crc.c src/core/bl_protocol.c src/library/samba/samba.c \
	  test/host/mock_hal.c test/host/test_protocol.c -o build/host/test_protocol
	./build/host/test_protocol

$(BUILD)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(ELF): $(OBJS)
	@mkdir -p $(dir $@)
	$(CC) $(OBJS) $(LDFLAGS) -o $@

$(HEX): $(ELF)
	$(OBJCOPY) -O ihex $< $@
$(BIN): $(ELF)
	$(OBJCOPY) -O binary $< $@

size: $(ELF)
	$(SIZE) $(ELF)

clean:
	rm -rf build

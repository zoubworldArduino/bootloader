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
ELF     := $(BUILD)/bootloader_$(APP).elf
HEX     := $(BUILD)/bootloader_$(APP).hex
BIN     := $(BUILD)/bootloader_$(APP).bin

# Architecture-agnostic core + protocol library shared by every target.
COMMON_SRCS := \
  src/core/bl_main.c \
  src/core/transport.c \
  src/core/bl_protocol.c \
  src/library/crc/crc.c

SRCS := $(COMMON_SRCS) $(TARGET_SRCS)
OBJS := $(sort $(patsubst %.S,$(BUILD)/%.o,$(patsubst %.c,$(BUILD)/%.o,$(SRCS))))
# Every build directory needed, created once via order-only prerequisites (race-free
# even under -j and when several targets build concurrently — no in-recipe mkdir race).
OBJDIRS := $(sort $(dir $(OBJS)) $(dir $(ELF)))

CMSIS_CORE ?= cmsis/core
INC := -Isrc/include -I$(CMSIS_CORE) $(TARGET_INC) -Isrc/library/crc -Isrc/library/samba

# C standard: gnu11 by default; a target .mk may override it (e.g. avr32-gcc 4.4.7
# predates C11 and only accepts gnu99). Host unit tests below stay on gnu11.
CSTD   ?= gnu11
CFLAGS := $(MCPU) $(CPU_DEF) $(INC) -std=$(CSTD) -Wall -Wextra \
          -ffunction-sections -fdata-sections -fno-common
ifeq ($(DEBUG),1)
  CFLAGS += -Og -g -DBL_DEBUG -DBL_VERBOSE
else
  CFLAGS += -Os
endif

# Arch-overridable link bits (ARM defaults; AVR .mk sets SPECS/LDEXTRA empty).
SPECS   ?= --specs=nano.specs --specs=nosys.specs
LDEXTRA ?= -T$(LINKER) -nostartfiles
LDFLAGS := $(MCPU) $(LDEXTRA) -Wl,--gc-sections \
           -Wl,-Map=$(BUILD)/bootloader_$(APP).map $(SPECS)

.PHONY: all size clean test
all: $(HEX) $(BIN) size

# Host unit tests (arch-agnostic core + protocol, mock HAL). No cross toolchain.
HOST_CC ?= gcc
HOST_INC := -Isrc/include -Isrc/library/crc -Isrc/library/samba -Isrc/library/hexparse -Isrc/library/blhex -Isrc/library/stk500 -Isrc/library/usb -Isrc/library/xmodem -Isrc/library/canopen -Isrc/library/modbus -Isrc/library/xcp -Isrc/library/isotp -Isrc/library/uds -Isrc/library/mcuboot
test:
	@mkdir -p build/host
	$(HOST_CC) -std=gnu11 -Wall -Wextra $(HOST_INC) \
	  src/library/crc/crc.c src/core/bl_protocol.c src/library/samba/samba.c \
	  test/host/mock_hal.c test/host/test_protocol.c -o build/host/test_protocol
	./build/host/test_protocol
	$(HOST_CC) -std=gnu11 -Wall -Wextra $(HOST_INC) \
	  src/library/crc/crc.c src/core/bl_protocol.c src/library/samba/samba.c \
	  test/host/mock_hal.c test/host/test_samba.c -o build/host/test_samba
	./build/host/test_samba
	$(HOST_CC) -std=gnu11 -Wall -Wextra $(HOST_INC) \
	  src/library/crc/crc.c src/core/bl_protocol.c \
	  src/library/hexparse/hexparse.c src/library/blhex/blhex.c \
	  test/host/mock_hal.c test/host/test_blhex.c -o build/host/test_blhex
	./build/host/test_blhex
	$(HOST_CC) -std=gnu11 -Wall -Wextra $(HOST_INC) \
	  src/library/crc/crc.c src/core/bl_protocol.c src/library/stk500/stk500.c \
	  test/host/mock_hal.c test/host/test_stk500.c -o build/host/test_stk500
	./build/host/test_stk500
	$(HOST_CC) -std=gnu11 -Wall -Wextra $(HOST_INC) \
	  src/library/usb/usb_device.c \
	  test/host/mock_usbd.c test/host/test_usb.c -o build/host/test_usb
	./build/host/test_usb
	$(HOST_CC) -std=gnu11 -Wall -Wextra $(HOST_INC) \
	  src/library/usb/usb_device.c src/library/usb/cdc_acm.c \
	  test/host/mock_usbd.c test/host/test_cdc.c -o build/host/test_cdc
	./build/host/test_cdc
	$(HOST_CC) -std=gnu11 -Wall -Wextra $(HOST_INC) \
	  src/library/usb/usb_device.c src/library/usb/dfu.c src/core/bl_protocol.c \
	  src/library/crc/crc.c test/host/mock_usbd.c test/host/mock_hal.c \
	  test/host/test_dfu.c -o build/host/test_dfu
	./build/host/test_dfu
	$(HOST_CC) -std=gnu11 -Wall -Wextra $(HOST_INC) \
	  src/library/usb/uf2.c src/core/bl_protocol.c src/library/crc/crc.c \
	  test/host/mock_hal.c test/host/test_uf2.c -o build/host/test_uf2
	./build/host/test_uf2
	$(HOST_CC) -std=gnu11 -Wall -Wextra $(HOST_INC) \
	  src/library/usb/uf2.c src/library/usb/uf2_msc.c src/core/bl_protocol.c \
	  src/library/crc/crc.c test/host/mock_usbd.c test/host/mock_hal.c \
	  test/host/test_uf2_msc.c -o build/host/test_uf2_msc
	./build/host/test_uf2_msc
	$(HOST_CC) -std=gnu11 -Wall -Wextra $(HOST_INC) \
	  src/library/xmodem/xmodem.c src/core/bl_protocol.c src/library/crc/crc.c \
	  test/host/mock_hal.c test/host/test_xmodem.c -o build/host/test_xmodem
	./build/host/test_xmodem
	$(HOST_CC) -std=gnu11 -Wall -Wextra $(HOST_INC) \
	  src/library/canopen/canopen.c src/core/bl_protocol.c src/library/crc/crc.c \
	  test/host/mock_hal.c test/host/test_canopen.c -o build/host/test_canopen
	./build/host/test_canopen
	$(HOST_CC) -std=gnu11 -Wall -Wextra $(HOST_INC) \
	  src/library/modbus/modbus.c src/core/bl_protocol.c src/library/crc/crc.c \
	  test/host/mock_hal.c test/host/test_modbus.c -o build/host/test_modbus
	./build/host/test_modbus
	$(HOST_CC) -std=gnu11 -Wall -Wextra $(HOST_INC) \
	  src/library/xcp/xcp.c src/core/bl_protocol.c src/library/crc/crc.c \
	  test/host/mock_hal.c test/host/test_xcp.c -o build/host/test_xcp
	./build/host/test_xcp
	$(HOST_CC) -std=gnu11 -Wall -Wextra $(HOST_INC) \
	  src/library/isotp/isotp.c \
	  test/host/test_isotp.c -o build/host/test_isotp
	./build/host/test_isotp
	$(HOST_CC) -std=gnu11 -Wall -Wextra $(HOST_INC) \
	  src/library/uds/uds.c src/library/isotp/isotp.c src/core/bl_protocol.c \
	  src/library/crc/crc.c test/host/mock_hal.c test/host/test_uds.c -o build/host/test_uds
	./build/host/test_uds
	$(HOST_CC) -std=gnu11 -Wall -Wextra $(HOST_INC) \
	  src/library/mcuboot/mcuboot.c src/core/bl_protocol.c src/library/crc/crc.c \
	  test/host/mock_hal.c test/host/test_mcuboot.c -o build/host/test_mcuboot
	./build/host/test_mcuboot
	$(HOST_CC) -std=gnu11 -Wall -Wextra $(HOST_INC) \
	  src/library/usb/usb_device.c src/library/usb/hid.c src/core/bl_protocol.c \
	  src/library/crc/crc.c test/host/mock_usbd.c test/host/mock_hal.c \
	  test/host/test_hid.c -o build/host/test_hid
	./build/host/test_hid

# Host uploaders (3 langs) build helpers.
.PHONY: host-c host-java
host-c:
	@mkdir -p build/host
	$(HOST_CC) -std=gnu11 -Wall -Isrc/include -Isrc/library/crc -Ihost/c \
	  host/c/blhex_upload.c host/c/serial_posix.c host/c/serial_win32.c \
	  src/library/crc/crc.c -o build/host/blhex_upload_c
host-java:
	@mkdir -p build/host/java
	javac -d build/host/java host/java/BlhexUpload.java

# Interop: each uploader (python/c/java) -> C blhex engine (host↔firmware cross-check).
.PHONY: test-interop
test-interop: host-c host-java
	@mkdir -p build/host
	$(HOST_CC) -std=gnu11 -Wall $(HOST_INC) src/library/crc/crc.c src/core/bl_protocol.c \
	  src/library/hexparse/hexparse.c src/library/blhex/blhex.c \
	  test/host/mock_hal.c test/host/blhex_pipe.c -o build/host/blhex_pipe
	@python3 host/python/blhex_upload.py --selftest
	@build/host/blhex_upload_c --selftest
	@java -cp build/host/java BlhexUpload --selftest
	@python3 -c "open('build/host/tiny.bin','wb').write(bytes(range(1,9)))"
	@exp="jump=0x00002000 flash@2000=0102030405060708"; \
	 for u in \
	   "python3 host/python/blhex_upload.py --dry-run build/host/tiny.bin --addr 0x2000 --go" \
	   "build/host/blhex_upload_c build/host/tiny.bin --addr 0x2000 --go --dry-run" \
	   "java -cp build/host/java BlhexUpload build/host/tiny.bin --addr 0x2000 --go --dry-run"; do \
	   out=$$($$u 2>/dev/null | ./build/host/blhex_pipe); \
	   echo "$$out" | grep -q "$$exp" && echo "  OK: $$u" || { echo "  FAIL: $$u -> $$out"; exit 1; }; \
	 done; echo "INTEROP OK (python, c, java)"

$(BUILD)/%.o: %.c | $(OBJDIRS)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/%.o: %.S | $(OBJDIRS)
	$(CC) $(CFLAGS) -c $< -o $@

$(ELF): $(OBJS) | $(OBJDIRS)
	$(CC) $(OBJS) $(LDFLAGS) -o $@

# Order-only directory targets: created once, never trigger a rebuild when their
# mtime changes. Each mkdir -p owns its full path, so concurrent target builds
# (different build/<target>/ trees) never touch the same directory.
$(OBJDIRS):
	@mkdir -p $@

$(HEX): $(ELF)
	$(OBJCOPY) -O ihex $< $@
$(BIN): $(ELF)
	$(OBJCOPY) -O binary $< $@

size: $(ELF)
	$(SIZE) $(ELF)

# Basic UART client/test app (directive #36): links at the app base (app.ld),
# the payload the bootloader programs and jumps to. Reuses the SAMD20 drivers.
APP_SRCS := \
  test/app_uart/app_main.c \
  src/samd20/startup/startup_samd20.c \
  src/samd20/hal_samd20.c \
  src/core/transport.c \
  src/samd20/driver/gclk/driver_gclk_U2102.c \
  src/samd20/driver/port/driver_port_U2210.c \
  src/samd20/driver/nvmctrl/driver_nvmctrl_U2207.c \
  src/samd20/driver/sercom/driver_sercom_U2201.c

.PHONY: testapp
testapp:
	@mkdir -p $(BUILD)
	$(CC) $(MCPU) $(CPU_DEF) $(INC) -std=gnu11 -Os -ffunction-sections -fdata-sections \
	  $(APP_SRCS) -Tsrc/linker/samd20j18_app.ld -nostartfiles -Wl,--gc-sections \
	  --specs=nano.specs --specs=nosys.specs -o $(BUILD)/app_uart.elf
	$(OBJCOPY) -O ihex $(BUILD)/app_uart.elf $(BUILD)/app_uart.hex
	$(OBJCOPY) -O binary $(BUILD)/app_uart.elf $(BUILD)/app_uart.bin
	$(SIZE) $(BUILD)/app_uart.elf

clean:
	rm -rf $(BUILD)

# Wipe the whole build tree (all targets + host). Kept separate from `clean` so a
# per-target clean never deletes a build/<other-target>/ tree that a concurrent
# build is compiling into (the cross-process race that produced spurious
# "can't create build/.../o: No such file" failures).
.PHONY: clean-all
clean-all:
	rm -rf build

# ESP32-S3 (Espressif, Xtensa LX7 dual-core) port

A 7th ISA instance: **Xtensa LX7** (32-bit, windowed-register ABI — not ARM, not
RISC-V, not 8-bit AVR). 3rd Espressif part after the ESP32-C3 (RISC-V) and is the
first Xtensa target. Same 3-layer architecture: the arch-agnostic `src/core` +
`src/library` are reused unchanged; only this driver layer is ESP32-S3-specific.

## ⚠️ Status: WRITTEN, NOT compiled/verified here

- `xtensa-esp32s3-elf-gcc` and **ESP-IDF** are **not installed** on this machine
  (`which xtensa-esp32s3-elf-gcc` → not found). So this port is **excluded from the
  build sweep** and is the Espressif analogue of the AT32UC3 port (written,
  toolchain-blocked). Unlike the ESP32-C3 port, it is **NOT** toolchain-verified.
- Register definitions in `soc/esp32s3_regs.h` are a **minimal, UNVERIFIED**,
  clean-room transcription from the *ESP32-S3 Technical Reference Manual* (NOT
  generated from esp-idf `soc` headers). `soc/esp32s3_rom.h` declares the ROM
  SPIFlash routines clean-room from the public ROM API.
- To build & verify: install the **Espressif Xtensa GNU toolchain** + **ESP-IDF**,
  then `make TARGET=esp32s3`. For a real flash writer, build with
  `-DBL_ESP32S3_HAVE_ROM_FLASH`, link this object into IRAM, and use esp-idf's
  ROM `.ld` (`esp32s3.rom.ld`) to resolve `esp_rom_spiflash_*` / `Cache_*`.

## Architecture notes (Xtensa LX7 vs ARM/RISC-V)

- **Windowed register ABI:** a0..a15 are a rotating window over a 64-entry physical
  file (WindowBase/WindowStart). `startup_esp32s3.S` resets the window bookkeeping
  and uses the **call0 (windowless)** ABI into C so no window spill/fill exceptions
  fire before vectors exist. This is the delicate part vs the RISC-V `_start`.
- **Exception vectors:** Xtensa dispatches through VECBASE-relative vectors
  (WindowOverflow/Underflow, Kernel/User/DoubleException, ...). The bootloader
  leans on the **ROM-installed VECBASE**; a standalone image must place the full
  `.WindowVectors` table and program VECBASE (TODO in the startup file).
- **Dual core:** only the **PRO core (core 0)** runs the bootloader; the APP core
  (core 1) stays in its ROM stall/park state and is not started.
- **Flash:** EXTERNAL SPI-NOR, executed in place (XIP) via MMU/cache. **Read** is a
  plain dereference of the IROM window (`0x42000000`); **erase/write** go through
  the ROM SPIFlash routines with the **instruction cache disabled** (and both
  cores quiesced) — shipped as a documented stub (`BL_ERR_UNSUPPORTED`) by default,
  exactly like the ESP32-C3 port, with the real ROM path behind a build flag.
- **UART0:** same Espressif UART IP as the ESP32-C3 — the polled FIFO logic in
  `driver/uart/driver_uart_esp32s3.c` is reused verbatim.
- **Jump to app:** plain call to the app entry in the IROM window (no ARM VTOR; on
  real silicon the ROM maps & starts the app via the partition table).

## Reused from the ESP32-C3 port (`src/esp32c3/`)

- UART0 driver logic (FIFO counts, baud divider, transport_drv_t shape).
- External-XIP flash model: read via cache window real, erase/write via ROM
  routines (stubbed), `bl_addr_t` == IROM virtual address.
- HAL structure (`hal_memmap_t`, clock-init delegated to ROM, erase trigger on an
  erased app slot, direct call jump).
- The `config.h` / `.mk` / linker `.ld` shapes.

The ISA underneath differs: **Xtensa** startup (windows, call0, ROM vectors)
replaces the RISC-V `_start`, and the toolchain is `xtensa-esp32s3-elf-gcc`.

## Target part

`esp32s3` (Xtensa LX7 dual-core, 512 KB internal SRAM, external SPI flash, USB-OTG
+ USB-serial-JTAG). Other ESP32 Xtensa parts (ESP32, ESP32-S2) differ in cores /
peripheral instances / memory map — add per-part regs + config.

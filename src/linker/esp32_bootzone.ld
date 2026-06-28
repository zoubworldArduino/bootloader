/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 * ESP32 (original, Xtensa LX6, dual-core). The external SPI flash is XIP-only; the
 * bootloader itself is loaded into INTERNAL SRAM by the ROM bootloader and executes
 * from there. The original ESP32 has 520 KB internal SRAM aliased into separate bus
 * windows: the instruction bus (IRAM) sees SRAM1 at 0x40080000 (128 KB up to
 * 0x400A0000) and the data bus (DRAM) sees SRAM2/1 at 0x3FFAE000. We place code in
 * the IRAM window and read/write data in the DRAM window; the symbol names match
 * startup_esp32.S (and the shared core), mirroring the ESP32-S3 / C3 linker scripts.
 *
 * ⚠️ NON-HARDWARE-VERIFIED: addresses/lengths are best-effort from the TRM and are
 *    toolchain-linked but NOT silicon-verified. A standalone (non-ROM) image must
 *    additionally place the Xtensa vector table (.WindowVectors etc.) at a
 *    VECBASE-aligned address — omitted here because the ROM provides usable vectors.
 */
OUTPUT_ARCH(xtensa)
ENTRY(_start)

/* Reserved bootloader region (how much SRAM the loaded image may occupy). */
BL_SIZE = DEFINED(BL_SIZE) ? BL_SIZE : 0x4000;   /* 16 KB */

MEMORY {
  iram (rx)  : ORIGIN = 0x40080000, LENGTH = BL_SIZE
  dram (rw)  : ORIGIN = 0x3FFAE000, LENGTH = 0x00010000   /* 64 KB window slice */
}

SECTIONS {
  .text : {
    . = ALIGN(4);
    _sfixed = .;
    /* Xtensa l32r reads its literal at a NEGATIVE offset, so every literal pool
     * MUST be placed before the code that uses it. The hand-written _start
     * (.section .init) emits its symbol-address literals into .init.literal, so
     * collect that pool ahead of KEEP(*(.init)). C objects built with
     * -mtext-section-literals carry their literals interleaved inside .text.*. */
    *(.init.literal)
    KEEP(*(.init))
    *(.literal .literal.*)        /* any remaining out-of-line literal pools   */
    *(.text .text.*)
    *(.rodata .rodata.*)
    . = ALIGN(4);
    _etext = .;
  } > iram

  .data : {
    . = ALIGN(4);
    _srelocate = .;
    *(.data .data.*)
    . = ALIGN(4);
    _erelocate = .;
  } > dram AT > iram

  .bss (NOLOAD) : {
    . = ALIGN(4);
    _szero = .;
    *(.bss .bss.*)
    *(COMMON)
    . = ALIGN(4);
    _ezero = .;
  } > dram

  .stack (NOLOAD) : {
    . = ALIGN(16);
    . = ORIGIN(dram) + LENGTH(dram);
    _estack = .;
  } > dram

  ASSERT(_etext - ORIGIN(iram) <= LENGTH(iram),
         "ERROR: ESP32 bootloader overflows BL_SIZE")
}

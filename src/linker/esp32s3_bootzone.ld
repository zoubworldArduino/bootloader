/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 * ESP32-S3 (Xtensa LX7, dual-core). The external SPI flash is XIP-only; the
 * bootloader itself is loaded into INTERNAL SRAM by the ROM bootloader and
 * executes from there. ESP32-S3 internal SRAM (512 KB) is aliased into two bus
 * windows: instruction bus (IRAM) @ 0x40370000 and data bus (DRAM) @ 0x3FC88000.
 * We place code in the IRAM window and read/write data in the DRAM window; the
 * symbol names match startup_esp32s3.S (and the shared core), mirroring the
 * ESP32-C3 / gd32 linker scripts.
 *
 * ⚠️ NON-COMPILABLE PORT: addresses/lengths are best-effort from the TRM and are
 *    NOT linker-verified (xtensa toolchain absent). A real build must also place
 *    the Xtensa vector table (.WindowVectors etc.) at a VECBASE-aligned address
 *    (1 KB on LX7) — omitted here because the ROM provides usable vectors.
 */
OUTPUT_ARCH(xtensa)
ENTRY(_start)

/* Reserved bootloader region (how much SRAM the loaded image may occupy). */
BL_SIZE = DEFINED(BL_SIZE) ? BL_SIZE : 0x4000;   /* 16 KB */

MEMORY {
  iram (rx)  : ORIGIN = 0x40370000, LENGTH = BL_SIZE
  dram (rw)  : ORIGIN = 0x3FC88000, LENGTH = 0x00010000   /* 64 KB window slice */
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
         "ERROR: ESP32-S3 bootloader overflows BL_SIZE")
}

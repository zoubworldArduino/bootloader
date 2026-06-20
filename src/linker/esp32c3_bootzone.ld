/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 * ESP32-C3 (RISC-V RV32IMC). The external SPI flash is XIP-only; the bootloader
 * itself is loaded into INTERNAL SRAM by the ROM first-stage loader and executes
 * from there. ESP32-C3 SRAM is one physical block aliased into two bus windows:
 *   instruction bus (IRAM) @ 0x4037C000 and data bus (DRAM) @ 0x3FC80000, 400 KB.
 * We place code in the IRAM window and read/write data in the DRAM window; the
 * symbol names match startup_esp32c3.S (and the shared core), mirroring gd32. */
OUTPUT_ARCH(riscv)
ENTRY(_start)

/* Reserved bootloader region (how much SRAM the loaded image may occupy). */
BL_SIZE = DEFINED(BL_SIZE) ? BL_SIZE : 0x4000;   /* 16 KB */

MEMORY {
  iram (rx)  : ORIGIN = 0x4037C000, LENGTH = BL_SIZE
  dram (rw)  : ORIGIN = 0x3FC80000, LENGTH = 0x00010000   /* 64 KB window slice */
}

SECTIONS {
  .text : {
    . = ALIGN(4);
    _sfixed = .;
    KEEP(*(.init))
    *(.text .text.*)
    *(.rodata .rodata.*)
    . = ALIGN(4);
    _etext = .;
  } > iram

  .data : {
    . = ALIGN(4);
    _srelocate = .;
    __global_pointer$ = . + 0x800;
    *(.sdata .sdata.*)
    *(.data .data.*)
    . = ALIGN(4);
    _erelocate = .;
  } > dram AT > iram

  .bss (NOLOAD) : {
    . = ALIGN(4);
    _szero = .;
    *(.sbss .sbss.*)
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
         "ERROR: ESP32-C3 bootloader overflows BL_SIZE")
}

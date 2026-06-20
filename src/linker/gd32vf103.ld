/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 * GD32VF103 RISC-V: flash 128KB @0x08000000, SRAM 32KB @0x20000000. BL in low flash. */
OUTPUT_ARCH(riscv)
ENTRY(_start)
BL_SIZE = DEFINED(BL_SIZE) ? BL_SIZE : 0x2000;
MEMORY {
  rom (rx)  : ORIGIN = 0x08000000, LENGTH = BL_SIZE
  ram (rwx) : ORIGIN = 0x20000000, LENGTH = 0x00008000
}
SECTIONS {
  .text : { . = ALIGN(4); _sfixed = .; KEEP(*(.init)) *(.text .text.*)
            *(.rodata .rodata.*) . = ALIGN(4); _etext = .; } > rom
  .data : { . = ALIGN(4); _srelocate = .; __global_pointer$ = . + 0x800;
            *(.sdata .sdata.*) *(.data .data.*) . = ALIGN(4); _erelocate = .; } > ram AT > rom
  .bss (NOLOAD) : { . = ALIGN(4); _szero = .; *(.sbss .sbss.*) *(.bss .bss.*) *(COMMON)
            . = ALIGN(4); _ezero = .; } > ram
  .stack (NOLOAD) : { . = ALIGN(16); . = ORIGIN(ram)+LENGTH(ram); _estack = .; } > ram
  ASSERT(_etext - ORIGIN(rom) <= LENGTH(rom), "ERROR: GD32 bootloader overflows BL_SIZE")
}

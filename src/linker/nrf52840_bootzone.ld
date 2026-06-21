/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 * nRF52840 bootloader at flash origin 0x00000000. App at BL_APP_BASE (config.h).
 * 1 MB internal flash @0x00000000, 256 KB RAM @0x20000000. */
OUTPUT_FORMAT("elf32-littlearm","elf32-littlearm","elf32-littlearm")
OUTPUT_ARCH(arm)
BL_SIZE = DEFINED(BL_SIZE) ? BL_SIZE : 0x8000;   /* 32 KB bootloader region */
MEMORY {
  rom (rx)  : ORIGIN = 0x00000000, LENGTH = BL_SIZE
  ram (rwx) : ORIGIN = 0x20000000, LENGTH = 0x00040000   /* 256 KB */
}
ENTRY(Reset_Handler)
SECTIONS {
  .text : { . = ALIGN(4); _sfixed = .; KEEP(*(.vectors .vectors.*))
    *(.text .text.*) *(.rodata .rodata.*) *(.glue_7) *(.glue_7t)
    . = ALIGN(4); _efixed = .; _etext = .; } > rom
  .data : { . = ALIGN(4); _srelocate = .; *(.ramfunc .ramfunc.*) *(.data .data.*)
    . = ALIGN(4); _erelocate = .; } > ram AT > rom
  .bss (NOLOAD) : { . = ALIGN(4); _szero = .; *(.bss .bss.*) *(COMMON)
    . = ALIGN(4); _ezero = .; } > ram
  .stack (NOLOAD) : { . = ALIGN(8); _sstack = .; . = ORIGIN(ram)+LENGTH(ram); _estack = .; } > ram
  ASSERT(_etext - ORIGIN(rom) <= LENGTH(rom), "ERROR: nRF52840 bootloader overflows BL_SIZE")
}

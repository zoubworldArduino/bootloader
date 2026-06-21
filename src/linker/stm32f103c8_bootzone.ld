/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 * STM32F103C8 ("blue pill"): flash 64KB @0x08000000, SRAM 20KB @0x20000000.
 * Bootloader lives in low flash (sector 0+); app at BL_APP_BASE. Cortex-M3. */
OUTPUT_FORMAT("elf32-littlearm","elf32-littlearm","elf32-littlearm")
OUTPUT_ARCH(arm)
BL_SIZE = DEFINED(BL_SIZE) ? BL_SIZE : 0x2000;
MEMORY {
  rom (rx)  : ORIGIN = 0x08000000, LENGTH = BL_SIZE
  ram (rwx) : ORIGIN = 0x20000000, LENGTH = 0x00005000   /* 20 KB */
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
  ASSERT(_etext - ORIGIN(rom) <= LENGTH(rom), "ERROR: STM32F103 bootloader overflows BL_SIZE")
}

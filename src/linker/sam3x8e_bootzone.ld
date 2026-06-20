/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 *
 * linker/sam3x8e_bootzone.ld
 * SAM3X8E (Arduino Due) bootloader in the boot zone (flash start @ 0x00080000).
 * App is built to start at 0x00084000 (after the 16 KB BL region). Cortex-M3.
 */
OUTPUT_FORMAT("elf32-littlearm", "elf32-littlearm", "elf32-littlearm")
OUTPUT_ARCH(arm)
SEARCH_DIR(.)

BL_SIZE = DEFINED(BL_SIZE) ? BL_SIZE : 0x4000;     /* 16 KB */

MEMORY
{
  rom (rx)  : ORIGIN = 0x00080000, LENGTH = BL_SIZE
  ram (rwx) : ORIGIN = 0x20070000, LENGTH = 0x00018000   /* 96 KB aliased SRAM */
}

ENTRY(Reset_Handler)

SECTIONS
{
  .text :
  {
    . = ALIGN(4);
    _sfixed = .;
    KEEP(*(.vectors .vectors.*))
    *(.text .text.* .gnu.linkonce.t.*)
    *(.rodata .rodata.* .gnu.linkonce.r.*)
    *(.glue_7) *(.glue_7t)
    . = ALIGN(4);
    _efixed = .;
    _etext = .;
  } > rom

  .data :
  {
    . = ALIGN(4);
    _srelocate = .;
    *(.ramfunc .ramfunc.*)
    *(.data .data.*)
    . = ALIGN(4);
    _erelocate = .;
  } > ram AT > rom

  .bss (NOLOAD) :
  {
    . = ALIGN(4);
    _szero = .;
    *(.bss .bss.*) *(COMMON)
    . = ALIGN(4);
    _ezero = .;
  } > ram

  .stack (NOLOAD) :
  {
    . = ALIGN(8);
    _sstack = .;
    . = ORIGIN(ram) + LENGTH(ram);
    _estack = .;
  } > ram

  ASSERT(_etext - ORIGIN(rom) <= LENGTH(rom),
         "ERROR: SAM3X bootloader overflows BL_SIZE boot region")
}

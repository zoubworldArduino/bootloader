/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/*
 * linker/same53j19a_bootzone.ld
 * Bootloader placed in the BOOT ZONE (flash start). Directive #32, case A.
 *
 * SAME53J19A: 512 KB flash @ 0x00000000, 192 KB SRAM @ 0x20000000, Cortex-M4F.
 * Exact sibling of the SAME51 family (NVMCTRL U2409, 8 KB block erase). The
 * bootloader only occupies the first BL_SIZE bytes; the client app starts at
 * BL_SIZE. Conventions follow Atmel/Microchip SAM startup symbols (CREDITS.md).
 */
OUTPUT_FORMAT("elf32-littlearm", "elf32-littlearm", "elf32-littlearm")
OUTPUT_ARCH(arm)
SEARCH_DIR(.)

BL_SIZE = DEFINED(BL_SIZE) ? BL_SIZE : 0x2000;   /* 8 KB default = one erase block */

MEMORY
{
  rom (rx)  : ORIGIN = 0x00000000, LENGTH = BL_SIZE
  ram (rwx) : ORIGIN = 0x20000000, LENGTH = 0x00030000   /* 192 KB */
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
  } > rom

  .relocate_init :
  {
    . = ALIGN(4);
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
         "ERROR: bootloader overflows BL_SIZE boot region")
}

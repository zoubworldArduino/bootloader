/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 *
 * linker/samv71q21b_bootzone.ld
 * SAMV71Q21B (Microchip, Cortex-M7) bootloader in the boot zone.
 * Internal flash starts at 0x00400000 (NOT 0x0 — note the SAMV7x map); the app is
 * built to start at 0x00404000 (after the 16 KB BL region). SRAM 384 KB @ 0x20400000.
 * Same C-runtime symbols as the SAM3X startup (reused): _sfixed,_etext,
 * _srelocate,_erelocate,_szero,_ezero,_estack.
 */
OUTPUT_FORMAT("elf32-littlearm", "elf32-littlearm", "elf32-littlearm")
OUTPUT_ARCH(arm)
SEARCH_DIR(.)

BL_SIZE = DEFINED(BL_SIZE) ? BL_SIZE : 0x4000;     /* 16 KB */

MEMORY
{
  rom (rx)  : ORIGIN = 0x00400000, LENGTH = BL_SIZE
  ram (rwx) : ORIGIN = 0x20400000, LENGTH = 0x00060000   /* 384 KB SRAM */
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
         "ERROR: SAMV71 bootloader overflows BL_SIZE boot region")
}

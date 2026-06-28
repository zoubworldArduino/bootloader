/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/*
 * linker/pic32cx1025sg61128_bootzone.ld
 * Bootloader placed in the BOOT ZONE (flash start). Directive #32, case A.
 *
 * Layout: the bootloader occupies [0x0000 .. BL_SIZE); the client application
 * starts at BL_SIZE (build the app with APP_ORIGIN=BL_SIZE). The reset vector
 * table is at 0x0000; the Cortex-M4F (ARMv7E-M) has VTOR, so the startup relocates
 * the table to the link base, allowing the same image to run relocated.
 *
 * PIC32CX1025SG61128: 1 MB flash @ 0x00000000 (XIP), 256 KB SRAM @ 0x20000000,
 * Cortex-M4F. Memory map is REAL, from the PIC32CX-SG61_DFP linker script. Symbol
 * conventions follow the Atmel/Microchip SAM startup (see CREDITS.md).
 */
OUTPUT_FORMAT("elf32-littlearm", "elf32-littlearm", "elf32-littlearm")
OUTPUT_ARCH(arm)
SEARCH_DIR(.)

/* Reserved bootloader region size (overridable: -Wl,--defsym,BL_SIZE=0x...). */
BL_SIZE = DEFINED(BL_SIZE) ? BL_SIZE : 0x4000;   /* 16 KB default (1 erase block aligned) */

MEMORY
{
  rom (rx)  : ORIGIN = 0x00000000, LENGTH = BL_SIZE
  ram (rwx) : ORIGIN = 0x20000000, LENGTH = 0x00040000   /* 256 KB */
}

ENTRY(Reset_Handler)

SECTIONS
{
  .text :
  {
    . = ALIGN(4);
    _sfixed = .;
    KEEP(*(.vectors .vectors.*))     /* vector table first @ 0x0000 */
    *(.text .text.* .gnu.linkonce.t.*)
    *(.rodata .rodata.* .gnu.linkonce.r.*)
    *(.glue_7) *(.glue_7t)
    . = ALIGN(4);
    _efixed = .;
  } > rom

  .relocate_init :          /* image of .data to copy to RAM at startup */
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

  /* Fail the link if the bootloader does not fit its reserved region. */
  ASSERT(_etext - ORIGIN(rom) <= LENGTH(rom),
         "ERROR: bootloader overflows BL_SIZE boot region")
}

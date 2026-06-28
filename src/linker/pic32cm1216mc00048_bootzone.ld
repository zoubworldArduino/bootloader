/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/*
 * linker/pic32cm1216mc00048_bootzone.ld
 * Bootloader placed in the BOOT ZONE (flash start). Directive #32, case A.
 *
 * Layout: the bootloader occupies [0x0000 .. BL_SIZE); the client application
 * starts at BL_SIZE (build the app with APP_ORIGIN=BL_SIZE). The reset vector
 * table is at 0x0000; the Cortex-M0+ (ARMv6-M) implements the VTOR option on SAM
 * parts, so the startup relocates the table to the link base.
 *
 * PIC32CM1216MC00048: 128 KB flash @ 0x00000000 (XIP), 16 KB SRAM @ 0x20000000,
 * Cortex-M0+. Conventions follow Atmel/Microchip SAM startup symbols (see
 * CREDITS.md).
 */
OUTPUT_FORMAT("elf32-littlearm", "elf32-littlearm", "elf32-littlearm")
OUTPUT_ARCH(arm)
SEARCH_DIR(.)

/* Reserved bootloader region size (overridable: -Wl,--defsym,BL_SIZE=0x...). */
BL_SIZE = DEFINED(BL_SIZE) ? BL_SIZE : 0x2000;   /* 8 KB default (row-aligned) */

MEMORY
{
  rom (rx)  : ORIGIN = 0x00000000, LENGTH = BL_SIZE
  ram (rwx) : ORIGIN = 0x20000000, LENGTH = 0x00004000   /* 16 KB */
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

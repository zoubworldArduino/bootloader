/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/*
 * linker/same54p20a_bootzone.ld
 * Bootloader placed in the BOOT ZONE (flash start). Directive #32, case A.
 *
 * Layout: our bootloader occupies [0x0000 .. BL_SIZE); the client application
 * starts at BL_SIZE. The reset vector table is at 0x0000 (no VTOR relocation
 * needed for the BL itself; the M4 startup still sets VTOR for robustness).
 *
 * SAME54P20A: 1024 KB flash @ 0x00000000, 256 KB SRAM @ 0x20000000, Cortex-M4F.
 * Register-identical to the SAME51 for flash/RAM; the NVMCTRL erase unit is an
 * 8 KB block, so BL_SIZE is one block and the app base (= BL_SIZE) is block-aligned.
 * Conventions follow Atmel/Microchip SAM startup symbols (see CREDITS.md).
 */
OUTPUT_FORMAT("elf32-littlearm", "elf32-littlearm", "elf32-littlearm")
OUTPUT_ARCH(arm)
SEARCH_DIR(.)

/* Reserved bootloader region size (overridable: -Wl,--defsym,BL_SIZE=0x...). */
BL_SIZE = DEFINED(BL_SIZE) ? BL_SIZE : 0x2000;   /* 8 KB default = one erase block */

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

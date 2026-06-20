/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/*
 * linker/samd20j18_boot2nd.ld
 * Bootloader placed at the START OF THE APPLICATION area, as a SECOND-STAGE
 * bootloader chained from a first-stage (factory/boot-zone) loader. Directive #32, case B.
 *
 * Layout: [0 .. STAGE1_SIZE) = first-stage loader; our 2nd-stage BL lives at
 * BL_ORIGIN (= STAGE1_SIZE) for BL_SIZE bytes; the client app starts at
 * BL_ORIGIN + BL_SIZE. The 2nd-stage startup MUST relocate the vector table
 * (SCB->VTOR = BL_ORIGIN) since it is not at 0x0.
 *
 * SAMD20J18: 256 KB flash @ 0x0, 32 KB SRAM @ 0x20000000, Cortex-M0+ (has VTOR).
 * Conventions follow Atmel/Microchip SAM startup symbols (see CREDITS.md).
 */
OUTPUT_FORMAT("elf32-littlearm", "elf32-littlearm", "elf32-littlearm")
OUTPUT_ARCH(arm)
SEARCH_DIR(.)

BL_ORIGIN = DEFINED(BL_ORIGIN) ? BL_ORIGIN : 0x2000;   /* after an 8 KB stage-1 */
BL_SIZE   = DEFINED(BL_SIZE)   ? BL_SIZE   : 0x2000;   /* 8 KB default          */

MEMORY
{
  rom (rx)  : ORIGIN = BL_ORIGIN,    LENGTH = BL_SIZE
  ram (rwx) : ORIGIN = 0x20000000,   LENGTH = 0x00008000
}

ENTRY(Reset_Handler)

SECTIONS
{
  .text :
  {
    . = ALIGN(4);
    _sfixed = .;
    KEEP(*(.vectors .vectors.*))     /* relocated vector table (VTOR=BL_ORIGIN) */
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
         "ERROR: 2nd-stage bootloader overflows BL_SIZE region")
}

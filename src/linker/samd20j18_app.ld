/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/*
 * linker/samd20j18_app.ld
 * CLIENT APPLICATION linked to run *after* the bootloader. Directive #32.
 *
 * The bootloader programs and then jumps here. The app's startup must set
 * SCB->VTOR = APP_ORIGIN so its vector table is found. Choose APP_ORIGIN to match
 * the bootloader placement:
 *   - BL in boot zone  : APP_ORIGIN = BL_SIZE           (e.g. 0x2000)
 *   - 2nd-stage BL     : APP_ORIGIN = BL_ORIGIN+BL_SIZE (e.g. 0x4000)
 *
 * SAMD20J18: 256 KB flash @ 0x0, 32 KB SRAM @ 0x20000000, Cortex-M0+.
 */
OUTPUT_FORMAT("elf32-littlearm", "elf32-littlearm", "elf32-littlearm")
OUTPUT_ARCH(arm)
SEARCH_DIR(.)

APP_ORIGIN = DEFINED(APP_ORIGIN) ? APP_ORIGIN : 0x2000;   /* after 8 KB boot-zone BL */
FLASH_END  = 0x00040000;                                  /* 256 KB */

MEMORY
{
  rom (rx)  : ORIGIN = APP_ORIGIN, LENGTH = FLASH_END - APP_ORIGIN
  ram (rwx) : ORIGIN = 0x20000000, LENGTH = 0x00008000
}

ENTRY(Reset_Handler)

SECTIONS
{
  .text :
  {
    . = ALIGN(4);
    _sfixed = .;
    KEEP(*(.vectors .vectors.*))     /* app vector table (VTOR=APP_ORIGIN) */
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

  ASSERT(_etext - ORIGIN(rom) <= LENGTH(rom), "ERROR: app overflows flash")
}

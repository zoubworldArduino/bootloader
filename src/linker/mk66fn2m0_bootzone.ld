/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/*
 * linker/mk66fn2m0_bootzone.ld
 * Bootloader in the BOOT ZONE (flash start). Directive #32, case A.
 *
 * NXP Kinetis MK66FN2M0: 2048 KB program flash @ 0x00000000; 256 KB SRAM split as
 * SRAM_L @ 0x1FFF0000 (64 KB) + SRAM_U @ 0x20000000 (192 KB) — contiguous, so it is
 * described as one 256 KB region. Cortex-M4F. SAME FTFE flash IP as the MK64FN1M0;
 * only the flash size differs (2 MB vs 1 MB) — irrelevant to the boot-zone layout
 * since the bootloader still occupies one BL_SIZE region at the bottom of flash.
 *
 * Kinetis-specific: the FLASH CONFIGURATION FIELD must sit at flash offset 0x400
 * (.flash_config). The FTFE command launcher runs from RAM (.ramfunc), so .ramfunc
 * is part of the .data image copied to RAM at startup.
 */
OUTPUT_FORMAT("elf32-littlearm", "elf32-littlearm", "elf32-littlearm")
OUTPUT_ARCH(arm)
SEARCH_DIR(.)

/* Reserved bootloader region size (overridable: -Wl,--defsym,BL_SIZE=0x...). */
BL_SIZE = DEFINED(BL_SIZE) ? BL_SIZE : 0x2000;   /* 8 KB default = 2 sectors */

MEMORY
{
  rom (rx)  : ORIGIN = 0x00000000, LENGTH = BL_SIZE
  ram (rwx) : ORIGIN = 0x1FFF0000, LENGTH = 0x00040000   /* 256 KB (SRAM_L+SRAM_U) */
}

ENTRY(Reset_Handler)

SECTIONS
{
  .text :
  {
    . = ALIGN(4);
    _sfixed = .;
    KEEP(*(.vectors .vectors.*))         /* vector table first @ 0x0000 */
    . = 0x400;
    KEEP(*(.flash_config))               /* flash configuration field @ 0x400 */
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
    *(.ramfunc .ramfunc.*)               /* FTFE launcher executes from RAM */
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

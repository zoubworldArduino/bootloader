/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 * Renesas RA4M1 (R7FA4M1AB) bootloader at flash origin 0x00000000. App at
 * BL_APP_BASE (config.h). 256 KB code flash @0x00000000, 32 KB SRAM @0x20000000.
 *
 * Renesas RA parts have an Option-Setting Memory (OFS) at fixed flash addresses
 * 0x400 (OFS0) / 0x404 (OFS1), which the FCU latches at reset to configure the
 * independent / window watchdog, LVD, etc. The startup file emits an .ofs section
 * (see startup_ra4m1.c) holding 0xFFFFFFFF for both words = the all-erased default,
 * which leaves the watchdogs OFF (auto-start disabled) so a polled bootloader runs
 * indefinitely. We pin that section here at 0x400 inside the .text output. */
OUTPUT_FORMAT("elf32-littlearm","elf32-littlearm","elf32-littlearm")
OUTPUT_ARCH(arm)
BL_SIZE = DEFINED(BL_SIZE) ? BL_SIZE : 0x8000;   /* 32 KB bootloader region */
MEMORY {
  rom (rx)  : ORIGIN = 0x00000000, LENGTH = BL_SIZE
  ram (rwx) : ORIGIN = 0x20000000, LENGTH = 0x00008000   /* 32 KB */
}
ENTRY(Reset_Handler)
SECTIONS {
  .text : {
    . = ALIGN(4); _sfixed = .;
    KEEP(*(.vectors .vectors.*))
    /* Renesas Option-Setting Memory: OFS0 @0x400, OFS1 @0x404, ID @0x408..0x440. */
    . = 0x400;
    KEEP(*(.ofs))
    *(.text .text.*) *(.rodata .rodata.*) *(.glue_7) *(.glue_7t)
    . = ALIGN(4); _efixed = .; _etext = .;
  } > rom
  .data : { . = ALIGN(4); _srelocate = .; *(.ramfunc .ramfunc.*) *(.data .data.*)
    . = ALIGN(4); _erelocate = .; } > ram AT > rom
  .bss (NOLOAD) : { . = ALIGN(4); _szero = .; *(.bss .bss.*) *(COMMON)
    . = ALIGN(4); _ezero = .; } > ram
  .stack (NOLOAD) : { . = ALIGN(8); _sstack = .; . = ORIGIN(ram)+LENGTH(ram); _estack = .; } > ram
  ASSERT(_etext - ORIGIN(rom) <= LENGTH(rom), "ERROR: RA4M1 bootloader overflows BL_SIZE")
}

/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 *
 * RP2040 bootloader linked into external QSPI flash, executed in place (XIP).
 *   boot2  : 256 bytes at flash origin 0x10000000 (.boot2), CRC32 in last 4 bytes
 *   vectors: at 0x10000100 (image entry the bootrom jumps to after boot2)
 *   app    : at BL_APP_BASE (after the bootloader region), set in config.h
 * SRAM is 264 KB at 0x20000000 (6 banks: 4x64KB striped + 2x4KB).
 */
OUTPUT_FORMAT("elf32-littlearm","elf32-littlearm","elf32-littlearm")
OUTPUT_ARCH(arm)
BL_SIZE = DEFINED(BL_SIZE) ? BL_SIZE : 0x8000;   /* 32 KB bootloader region */
MEMORY {
  boot2 (rx) : ORIGIN = 0x10000000, LENGTH = 0x100
  rom   (rx) : ORIGIN = 0x10000100, LENGTH = BL_SIZE - 0x100
  ram   (rwx): ORIGIN = 0x20000000, LENGTH = 0x00042000   /* 264 KB */
}
ENTRY(Reset_Handler)
SECTIONS {
  /* Stage-2: bootrom loads first 256 bytes, checks CRC32, then runs them. */
  .boot2 : {
    KEEP(*(.boot2))
    . = ORIGIN(boot2) + LENGTH(boot2);   /* force the full 256-byte block */
  } > boot2

  .text : { . = ALIGN(4); _sfixed = .; KEEP(*(.vectors .vectors.*))
    *(.text .text.*) *(.rodata .rodata.*) *(.glue_7) *(.glue_7t)
    . = ALIGN(4); _efixed = .; _etext = .; } > rom

  .data : { . = ALIGN(4); _srelocate = .; *(.ramfunc .ramfunc.*) *(.data .data.*)
    . = ALIGN(4); _erelocate = .; } > ram AT > rom

  .bss (NOLOAD) : { . = ALIGN(4); _szero = .; *(.bss .bss.*) *(COMMON)
    . = ALIGN(4); _ezero = .; } > ram

  .stack (NOLOAD) : { . = ALIGN(8); _sstack = .; . = ORIGIN(ram)+LENGTH(ram); _estack = .; } > ram

  ASSERT(_etext - ORIGIN(rom) <= LENGTH(rom), "ERROR: RP2040 bootloader overflows BL_SIZE")
}

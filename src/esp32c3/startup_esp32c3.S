/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/* ESP32-C3 RISC-V RV32IMC startup: set sp/gp, copy .data, zero .bss, call bl_main.
 * The bootloader image is loaded into internal SRAM by the ROM first-stage loader
 * and executed from there (the external SPI flash is reserved for the app, XIP).
 * Modeled on src/gd32vf103/startup_riscv.S. */
    .section .init, "ax"
    .global _start
    .type _start, @function
_start:
    .option push
    .option norelax
    la   gp, __global_pointer$
    .option pop
    la   sp, _estack

    /* copy .data: load image at _etext -> [_srelocate, _erelocate) */
    la   a0, _etext
    la   a1, _srelocate
    la   a2, _erelocate
1:  bgeu a1, a2, 2f
    lw   t0, 0(a0)
    sw   t0, 0(a1)
    addi a0, a0, 4
    addi a1, a1, 4
    j    1b
2:
    /* zero .bss: [_szero, _ezero) */
    la   a0, _szero
    la   a1, _ezero
3:  bgeu a0, a1, 4f
    sw   zero, 0(a0)
    addi a0, a0, 4
    j    3b
4:
    call bl_main
5:  j    5b
    .size _start, . - _start

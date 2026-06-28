/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/*
 * ESP32 (original, Xtensa LX6 DUAL-CORE) startup — PRO cpu / core 0 only.
 *
 * This mirrors the ESP32-S3 (LX7) _start: the minimal Xtensa bring-up sequence
 * (windowed-register ABI) is identical between LX6 and LX7 for our purposes; the
 * SoC-specific differences (peripheral/flash addresses, ROM routines) live in the
 * regs/driver layer, not here.
 *
 * WINDOWED REGISTER ABI: Xtensa LX6 uses a rotating register window. On reset the
 * window bookkeeping (WindowBase/WindowStart) and PS/SAR must be set BEFORE any
 * windowed `call*`/`entry`, or window over/underflow exceptions fire with no
 * handler. We force PS to kernel-mode/INTLEVEL=15/EXCM, reset WindowBase=0 /
 * WindowStart=1, and enter C via the windowless call0 ABI so we never spill.
 *
 * EXCEPTION VECTORS: the ROM installs a usable VECBASE before handing control to
 * the 2nd-stage image, so the bootloader leans on the ROM vectors (same as the S3
 * port). A standalone image would place the full .WindowVectors / *ExceptionVector
 * table at a VECBASE-aligned address and program VECBASE here.
 *
 * DUAL CORE: only the PRO cpu (core 0) runs this. The APP cpu (core 1) is left in
 * its ROM stall/park state (DPORT APPCPU clock-gated by the ROM 2nd-stage); it is
 * NOT started here. A flash writer would additionally keep it quiesced while the
 * instruction cache is disabled — see driver_spiflash_esp32.c.
 *
 * What this minimal _start does (single call0-ABI path into C):
 *  1. Mask interrupts / set a safe PS (kernel mode, INTLEVEL=15, EXCM).
 *  2. Reset the register-window bookkeeping (WindowBase=0, WindowStart=1), SAR=0.
 *  3. Load the stack pointer (a1 is the SP on Xtensa).
 *  4. Copy .data, zero .bss (same layout symbols as the C3/S3 startups).
 *  5. Call bl_main() and spin.
 */

    .section .init, "ax"
    .global _start
    .type _start, @function
    .align 4
_start:
    /* 1. Safe processor state: INTLEVEL=15 (mask), EXCM=1, kernel ring. */
    movi    a0, 0x001F          /* PS: INTLEVEL=0xF (15), EXCM set            */
    wsr     a0, ps
    rsync

    /* 2. Reset register-window bookkeeping so window over/underflow is sane. */
    movi    a0, 0
    wsr     a0, windowbase
    movi    a0, 1
    wsr     a0, windowstart
    rsync
    movi    a0, 0
    wsr     a0, sar

    /* 3. Stack pointer = top of DRAM (a1 is the Xtensa SP). */
    movi    a1, _estack

    /* 4a. copy .data: load image at _etext -> [_srelocate, _erelocate) */
    movi    a2, _etext          /* src (LMA in IRAM)                          */
    movi    a3, _srelocate      /* dst start (DRAM)                           */
    movi    a4, _erelocate      /* dst end                                    */
.Lcopy:
    bgeu    a3, a4, .Lbss
    l32i    a5, a2, 0
    s32i    a5, a3, 0
    addi    a2, a2, 4
    addi    a3, a3, 4
    j       .Lcopy

    /* 4b. zero .bss: [_szero, _ezero) */
.Lbss:
    movi    a3, _szero
    movi    a4, _ezero
    movi    a5, 0
.Lzero:
    bgeu    a3, a4, .Lmain
    s32i    a5, a3, 0
    addi    a3, a3, 4
    j       .Lzero

    /* 5. Enter C. call0 ABI (windowless) — bl_main never returns. */
.Lmain:
    call0   bl_main
.Lhalt:
    j       .Lhalt

    /* TODO(HW): for a standalone (non-ROM) ESP32 image, install the full Xtensa
     * vector table (.WindowVectors, .Level2..6InterruptVector,
     * KernelExceptionVector, UserExceptionVector, DoubleExceptionVector) at
     * VECBASE and program VECBASE here, instead of relying on the ROM vectors. */
    .size _start, . - _start

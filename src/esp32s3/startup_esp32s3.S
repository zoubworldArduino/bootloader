/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/*
 * ESP32-S3 Xtensa LX7 startup (PRO core / core 0).
 *
 * ⚠️ NON-COMPILABLE / UNVERIFIED: the Xtensa toolchain (xtensa-esp32s3-elf-gcc)
 *    and esp-idf are ABSENT on this machine, so this file is WRITTEN from the
 *    Xtensa ISA reference + ESP32-S3 TRM but NOT assembled/verified. Treat like
 *    the AT32UC3 port (written, toolchain-blocked).
 *
 * WHY THIS IS HARDER THAN THE RISC-V (ESP32-C3) _start:
 *  - WINDOWED REGISTER ABI: Xtensa LX7 uses a rotating register window (a0..a15
 *    visible at a time out of a 64-entry physical file). On reset the window
 *    state (WindowBase/WindowStart) and the special registers (PS, SAR, ...) must
 *    be initialised BEFORE any `call*`/`entry`, otherwise window-overflow/underflow
 *    exceptions fire with no handler installed. We force PS to a known kernel-mode,
 *    no-window-exception value and reset WindowBase/WindowStart, then set up a
 *    "call0" (windowless) frame for the C entry so we never spill windows.
 *  - EXCEPTION VECTORS: Xtensa dispatches through VECBASE-relative vectors
 *    (WindowOverflow4/8/12, WindowUnderflow*, KernelExceptionVector,
 *    UserExceptionVector, DoubleExceptionVector, ...). A complete port must place a
 *    real vector table (.WindowVectors etc.) at VECBASE and program the VECBASE
 *    special register. The ROM installs a usable VECBASE before handing off, so the
 *    bootloader leans on the ROM's vectors here; a standalone image would need the
 *    full table. See the TODO below.
 *  - DUAL CORE: only the PRO core (core 0) runs the bootloader. The APP core
 *    (core 1) is left in its ROM stall/park state and is NOT started here.
 *
 * What this minimal _start does (single, call0-ABI path into C):
 *  1. Mask interrupts / set a safe PS (kernel mode, INTLEVEL=15, EXCM, no windowed
 *     call exceptions on this initial frame).
 *  2. Reset the register-window bookkeeping (WindowBase=0, WindowStart=1).
 *  3. Load the stack pointer (a1 is the SP on Xtensa).
 *  4. Copy .data, zero .bss (same layout symbols as the C3/gd32 startups).
 *  5. Call bl_main() and spin.
 *
 * NOTE: the exact special-register encodings (PS bits, WSR/RSR mnemonics) and the
 * presence of the windowed-call exception path depend on the LX7 config; the
 * sequence below is the conventional bare-metal Xtensa bring-up and MUST be
 * validated against xtensa-esp32s3-elf-gcc + the core's xtensa-config before use.
 */

    .section .init, "ax"
    .global _start
    .type _start, @function
    .align 4
_start:
    /* 1. Safe processor state: INTLEVEL=15 (mask), EXCM=1, kernel ring.
     *    movi a0,0x... ; wsr a0, PS ; rsync */
    movi    a0, 0x001F          /* PS: INTLEVEL=0xF (15), EXCM set            */
    wsr     a0, ps
    rsync

    /* 2. Reset register-window bookkeeping so window over/underflow is sane. */
    movi    a0, 0
    wsr     a0, windowbase
    movi    a0, 1
    wsr     a0, windowstart
    rsync

    /* (A full port would also: wsr VECBASE here, and wsr a0, SAR=0.) */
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

    /* TODO(HW): install the full Xtensa vector table (.WindowVectors,
     * .Level2..6InterruptVector, KernelExceptionVector, UserExceptionVector,
     * DoubleExceptionVector) at VECBASE and program VECBASE here, instead of
     * relying on the ROM's vectors. Required for a standalone (non-ROM) image. */
    .size _start, . - _start

/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file startup_pic32cx.c
 * \brief Cortex-M4F (ARMv7E-M) startup for the PIC32CX-SG (Microchip): vector
 *        table, Reset_Handler, C runtime init, VTOR relocation, then bl_main().
 *
 * The ARMv7E-M vector table carries the classic fault set (MemManage @4, BusFault
 * @5, UsageFault @6 — but NO SecureFault, unlike the ARMv8-M PIC32CK/PIC32CZ M33
 * siblings), then SVCall @11, DebugMonitor @12, PendSV @14 and SysTick @15. The
 * core has VTOR, so the startup relocates the vector table to the link base,
 * allowing the same image to run in the boot zone (VTOR=0) or relocated as a
 * 2nd-stage bootloader. Linker symbols come from the *_bootzone.ld script.
 *
 * The FPU is present on the M4F but the polled bootloader does not use floating
 * point and builds with the soft-float ABI (matching atsame54p20a.mk), so CPACR
 * is left at its reset state (FPU disabled).
 */
#include "mcu.h"
#include "bl_app.h"

/* Linker-provided symbols (pic32cx1025sg61xxx_bootzone.ld). */
extern uint32_t _sfixed;        /* start of .text (vector table)        */
extern uint32_t _etext;         /* end of .text = start of .data source */
extern uint32_t _srelocate, _erelocate;   /* .data dest in RAM          */
extern uint32_t _szero, _ezero;           /* .bss                       */
extern uint32_t _estack;        /* initial stack pointer                */

void Reset_Handler(void);
void Dummy_Handler(void) { while (1) {} }

/* Core exceptions aliased to a safe trap unless overridden (ARMv7E-M). */
void NMI_Handler(void)          __attribute__((weak, alias("Dummy_Handler")));
void HardFault_Handler(void)    __attribute__((weak, alias("Dummy_Handler")));
void MemManage_Handler(void)    __attribute__((weak, alias("Dummy_Handler")));
void BusFault_Handler(void)     __attribute__((weak, alias("Dummy_Handler")));
void UsageFault_Handler(void)   __attribute__((weak, alias("Dummy_Handler")));
void SVC_Handler(void)          __attribute__((weak, alias("Dummy_Handler")));
void DebugMon_Handler(void)     __attribute__((weak, alias("Dummy_Handler")));
void PendSV_Handler(void)       __attribute__((weak, alias("Dummy_Handler")));
void SysTick_Handler(void)      __attribute__((weak, alias("Dummy_Handler")));

/* Minimal ARMv7E-M vector table: classic fault set (no SecureFault) then
 * SVC/PendSV/SysTick. Peripheral IRQs default-trap (polled bootloader). */
__attribute__((section(".vectors"), used))
const void *const exception_table[] = {
    (const void *)(&_estack),       /* 0  Initial Main Stack Pointer */
    (const void *)Reset_Handler,    /* 1  Reset                      */
    (const void *)NMI_Handler,      /* 2  NMI                        */
    (const void *)HardFault_Handler,/* 3  HardFault                  */
    (const void *)MemManage_Handler,/* 4  MemManage                  */
    (const void *)BusFault_Handler, /* 5  BusFault                   */
    (const void *)UsageFault_Handler,/*6  UsageFault                 */
    0, 0, 0, 0,                     /* 7..10 reserved                */
    (const void *)SVC_Handler,      /* 11 SVCall                     */
    (const void *)DebugMon_Handler, /* 12 DebugMonitor               */
    0,                              /* 13 reserved                   */
    (const void *)PendSV_Handler,   /* 14 PendSV                     */
    (const void *)SysTick_Handler,  /* 15 SysTick                    */
    /* 16.. peripheral IRQs default-trap (polled bootloader) */
};

void Reset_Handler(void)
{
    /* Relocate the vector table to our link base (no-op at 0x0, required else). */
    SCB->VTOR = ((uint32_t)&_sfixed) & SCB_VTOR_TBLOFF_Msk;

    /* Copy .data from flash (_etext) to RAM (_srelocate.._erelocate). */
    uint32_t *src = &_etext;
    for (uint32_t *dst = &_srelocate; dst < &_erelocate; )
        *dst++ = *src++;

    /* Zero .bss (_szero.._ezero). */
    for (uint32_t *bss = &_szero; bss < &_ezero; )
        *bss++ = 0u;

    bl_main();                  /* never returns */
    while (1) {}
}

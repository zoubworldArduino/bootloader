/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file startup_pic32ck.c
 * \brief Cortex-M33 (ARMv8-M mainline) startup for the PIC32CK2051SG01100
 *        (Microchip): vector table, Reset_Handler, C runtime init, VTOR
 *        relocation, then bl_main().
 *
 * Unlike the M23/M0+ ports, the ARMv8-M MAINLINE vector table carries the full set
 * of fault exceptions (MemManage @4, BusFault @5, UsageFault @6, SecureFault @7 —
 * the latter being ARMv8-M specific), then SVCall @11, DebugMonitor @12, PendSV @14
 * and SysTick @15, matching the M4/M7 (ARMv7-M) layout plus SecureFault. The core
 * has VTOR, so the startup relocates the vector table to the link base, allowing
 * the same image to run in the boot zone (VTOR=0) or relocated as a 2nd-stage BL.
 * Linker symbols come from src/linker/pic32ck2051sg01100_bootzone.ld.
 *
 * TrustZone: the bootloader does not configure the SAU/IDAU; the device boots
 * Secure and we run Secure with full access. No NSC veneers are emitted.
 */
#include "mcu.h"
#include "bl_app.h"

/* Linker-provided symbols (pic32ck2051sg01100_bootzone.ld). */
extern uint32_t _sfixed;        /* start of .text (vector table)        */
extern uint32_t _etext;         /* end of .text = start of .data source */
extern uint32_t _srelocate, _erelocate;   /* .data dest in RAM          */
extern uint32_t _szero, _ezero;           /* .bss                       */
extern uint32_t _estack;        /* initial stack pointer                */

void Reset_Handler(void);
void Dummy_Handler(void) { while (1) {} }

/* Core exceptions aliased to a safe trap unless overridden (ARMv8-M mainline). */
void NMI_Handler(void)          __attribute__((weak, alias("Dummy_Handler")));
void HardFault_Handler(void)    __attribute__((weak, alias("Dummy_Handler")));
void MemManage_Handler(void)    __attribute__((weak, alias("Dummy_Handler")));
void BusFault_Handler(void)     __attribute__((weak, alias("Dummy_Handler")));
void UsageFault_Handler(void)   __attribute__((weak, alias("Dummy_Handler")));
void SecureFault_Handler(void)  __attribute__((weak, alias("Dummy_Handler")));
void SVC_Handler(void)          __attribute__((weak, alias("Dummy_Handler")));
void DebugMon_Handler(void)     __attribute__((weak, alias("Dummy_Handler")));
void PendSV_Handler(void)       __attribute__((weak, alias("Dummy_Handler")));
void SysTick_Handler(void)      __attribute__((weak, alias("Dummy_Handler")));

/* Minimal ARMv8-M mainline vector table: full fault set then SVC/PendSV/SysTick.
 * Peripheral IRQs default-trap (polled bootloader). */
__attribute__((section(".vectors"), used))
const void *const exception_table[] = {
    (const void *)(&_estack),       /* 0  Initial Main Stack Pointer */
    (const void *)Reset_Handler,    /* 1  Reset                      */
    (const void *)NMI_Handler,      /* 2  NMI                        */
    (const void *)HardFault_Handler,/* 3  HardFault                  */
    (const void *)MemManage_Handler,/* 4  MemManage                  */
    (const void *)BusFault_Handler, /* 5  BusFault                   */
    (const void *)UsageFault_Handler,/*6  UsageFault                 */
    (const void *)SecureFault_Handler,/*7 SecureFault (ARMv8-M)      */
    0, 0, 0,                        /* 8..10 reserved                */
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

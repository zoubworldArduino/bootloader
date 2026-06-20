/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file startup_samd20.c
 * \brief Cortex-M0+ startup for ATSAMD20: vector table, Reset_Handler, C runtime
 *        init, vector relocation, then hand off to bl_main().
 *
 * Works for all three placements (directive #32): in the boot zone VTOR stays 0;
 * as a 2nd-stage BL or as an app, VTOR is set to the link base so the relocated
 * vector table is used. Symbols come from the linker scripts in linker/.
 * Conventions follow Atmel/Microchip SAM startup (see CREDITS.md).
 */
#include "samd20j18.h"
#include "bl_app.h"

/* Linker-provided symbols. */
extern uint32_t _sfixed;        /* start of .text (vector table)        */
extern uint32_t _etext;         /* end of .text = start of .data source */
extern uint32_t _srelocate, _erelocate;   /* .data dest in RAM          */
extern uint32_t _szero, _ezero;           /* .bss                       */
extern uint32_t _estack;        /* initial stack pointer                */

void Reset_Handler(void);
void Default_Handler(void);
void Dummy_Handler(void) { while (1) {} }

/* Core system exceptions aliased to a safe trap unless overridden. */
void NMI_Handler(void)        __attribute__((weak, alias("Dummy_Handler")));
void HardFault_Handler(void)  __attribute__((weak, alias("Dummy_Handler")));
void SVC_Handler(void)        __attribute__((weak, alias("Dummy_Handler")));
void PendSV_Handler(void)     __attribute__((weak, alias("Dummy_Handler")));
void SysTick_Handler(void)    __attribute__((weak, alias("Dummy_Handler")));

/* Minimal vector table: [0]=MSP, [1]=Reset, core exceptions. Peripheral IRQs are
 * not needed by a polled bootloader; they trap via Default_Handler. */
__attribute__((section(".vectors"), used))
const void *const exception_table[] = {
    (const void *)(&_estack),   /* 0  Initial Main Stack Pointer */
    (const void *)Reset_Handler,/* 1  Reset                      */
    (const void *)NMI_Handler,  /* 2  NMI                        */
    (const void *)HardFault_Handler, /* 3 HardFault              */
    0, 0, 0, 0, 0, 0, 0,        /* 4..10 reserved (ARMv6-M)      */
    (const void *)SVC_Handler,  /* 11 SVCall                     */
    0, 0,                       /* 12,13 reserved                */
    (const void *)PendSV_Handler,/* 14 PendSV                    */
    (const void *)SysTick_Handler,/* 15 SysTick                  */
    /* 16.. peripheral IRQs default-trap */
};

void Default_Handler(void) { while (1) {} }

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

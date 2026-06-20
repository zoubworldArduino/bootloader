/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file startup_rp2040.c
 * \brief Cortex-M0+ startup for the RP2040 bootloader. The bootrom loads boot2
 *        (first 256 bytes of flash) which sets up XIP/SSI and jumps to the image
 *        entry at flash_base + 0x100. That entry is the vector table below:
 *        [0]=MSP, [1]=Reset_Handler. Reset_Handler sets VTOR to the table base,
 *        copies .data, zeroes .bss, then calls bl_main().
 *
 * Single core: the bootrom parks core 1 in a wait loop, so we never touch it.
 * Conventions follow the ARM Cortex-M / Pico SDK crt0 (see CREDITS.md).
 */
#include "mcu.h"
#include "bl_app.h"

/* Linker-provided symbols (src/linker/rp2040_bootzone.ld). */
extern uint32_t _sfixed;        /* start of .text (vector table)        */
extern uint32_t _etext;         /* end of .text = start of .data source */
extern uint32_t _srelocate, _erelocate;   /* .data dest in RAM          */
extern uint32_t _szero, _ezero;           /* .bss                       */
extern uint32_t _estack;        /* initial stack pointer                */

void Reset_Handler(void);
void Default_Handler(void);
void Dummy_Handler(void) { while (1) {} }

void NMI_Handler(void)        __attribute__((weak, alias("Dummy_Handler")));
void HardFault_Handler(void)  __attribute__((weak, alias("Dummy_Handler")));
void SVC_Handler(void)        __attribute__((weak, alias("Dummy_Handler")));
void PendSV_Handler(void)     __attribute__((weak, alias("Dummy_Handler")));
void SysTick_Handler(void)    __attribute__((weak, alias("Dummy_Handler")));

/* Minimal ARMv6-M vector table. The polled bootloader needs no peripheral IRQs;
 * they trap via Default_Handler. boot2 jumps to flash_base+0x100, where this
 * table is placed by the linker (.vectors right after the .boot2 block). */
__attribute__((section(".vectors"), used))
const void *const exception_table[] = {
    (const void *)(&_estack),        /* 0  Initial Main Stack Pointer */
    (const void *)Reset_Handler,     /* 1  Reset                      */
    (const void *)NMI_Handler,       /* 2  NMI                        */
    (const void *)HardFault_Handler, /* 3  HardFault                  */
    0, 0, 0, 0, 0, 0, 0,             /* 4..10 reserved (ARMv6-M)      */
    (const void *)SVC_Handler,       /* 11 SVCall                     */
    0, 0,                            /* 12,13 reserved                */
    (const void *)PendSV_Handler,    /* 14 PendSV                     */
    (const void *)SysTick_Handler,   /* 15 SysTick                    */
    /* 16.. peripheral IRQs default-trap */
};

void Default_Handler(void) { while (1) {} }

void Reset_Handler(void)
{
    /* Point VTOR at our vector table (flash_base + boot2 = link base of .vectors). */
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

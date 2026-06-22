/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file startup_saml11.c
 * \brief Cortex-M23 (ARMv8-M baseline) startup for the ATSAML11E16A
 *        (Microchip/Atmel): vector table, Reset_Handler, C runtime init, VTOR
 *        relocation, then bl_main().
 *
 * The M23 vector table layout matches the M0+ (ARMv6-M) one used by the SAMD20
 * port — same reserved slots, SVCall at 11, PendSV at 14, SysTick at 15, no
 * MemManage/BusFault/UsageFault entries (those are ARMv7-M only). The difference
 * from M0+ is purely architectural (ARMv8-M baseline core via core_cm23.h); the
 * startup sequence is identical. ARMv8-M baseline has VTOR, so we relocate the
 * vector table to the link base, which lets this image run in the boot zone
 * (VTOR=0) or relocated as a 2nd-stage BL / app. Linker symbols come from
 * src/linker/saml11e16a_bootzone.ld. Conventions follow Atmel/Microchip SAM
 * startup (see CREDITS.md).
 *
 * TrustZone: the bootloader does not configure the SAU/IDAU; the device boots
 * Secure and we run Secure with full access. No NSC veneers are emitted.
 */
#include "mcu.h"
#include "bl_app.h"

/* Linker-provided symbols (saml11e16a_bootzone.ld). */
extern uint32_t _sfixed;        /* start of .text (vector table)        */
extern uint32_t _etext;         /* end of .text = start of .data source */
extern uint32_t _srelocate, _erelocate;   /* .data dest in RAM          */
extern uint32_t _szero, _ezero;           /* .bss                       */
extern uint32_t _estack;        /* initial stack pointer                */

void Reset_Handler(void);
void Dummy_Handler(void) { while (1) {} }

/* Core exceptions aliased to a safe trap unless overridden (ARMv8-M baseline). */
void NMI_Handler(void)        __attribute__((weak, alias("Dummy_Handler")));
void HardFault_Handler(void)  __attribute__((weak, alias("Dummy_Handler")));
void SVC_Handler(void)        __attribute__((weak, alias("Dummy_Handler")));
void PendSV_Handler(void)     __attribute__((weak, alias("Dummy_Handler")));
void SysTick_Handler(void)    __attribute__((weak, alias("Dummy_Handler")));

/* Minimal vector table: [0]=MSP, [1]=Reset, core exceptions. ARMv8-M baseline
 * shares the ARMv6-M reserved-slot layout. Peripheral IRQs default-trap. */
__attribute__((section(".vectors"), used))
const void *const exception_table[] = {
    (const void *)(&_estack),    /* 0  Initial Main Stack Pointer */
    (const void *)Reset_Handler, /* 1  Reset                      */
    (const void *)NMI_Handler,   /* 2  NMI                        */
    (const void *)HardFault_Handler, /* 3 HardFault               */
    0, 0, 0, 0, 0, 0, 0,         /* 4..10 reserved (ARMv8-M baseline) */
    (const void *)SVC_Handler,   /* 11 SVCall                     */
    0, 0,                        /* 12,13 reserved                */
    (const void *)PendSV_Handler,/* 14 PendSV                     */
    (const void *)SysTick_Handler,/* 15 SysTick                   */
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

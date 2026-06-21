/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file startup_tm4c123.c
 * \brief Cortex-M4F startup for the TM4C123GH6PM (Texas Instruments Tiva C):
 *        vector table, Reset_Handler, C runtime init, VTOR relocation, then
 *        bl_main(). ARMv7-M exception layout (MemManage/Bus/Usage faults), same as
 *        the SAM3X/STM32F4/nRF52840 ports. Linker symbols come from
 *        src/linker/tm4c123_bootzone.ld.
 */
#include "mcu.h"
#include "bl_app.h"

extern uint32_t _sfixed, _etext, _srelocate, _erelocate, _szero, _ezero, _estack;

void Reset_Handler(void);
void Dummy_Handler(void) { while (1) {} }
void NMI_Handler(void)        __attribute__((weak, alias("Dummy_Handler")));
void HardFault_Handler(void)  __attribute__((weak, alias("Dummy_Handler")));
void MemManage_Handler(void)  __attribute__((weak, alias("Dummy_Handler")));
void BusFault_Handler(void)   __attribute__((weak, alias("Dummy_Handler")));
void UsageFault_Handler(void) __attribute__((weak, alias("Dummy_Handler")));
void SVC_Handler(void)        __attribute__((weak, alias("Dummy_Handler")));
void PendSV_Handler(void)     __attribute__((weak, alias("Dummy_Handler")));
void SysTick_Handler(void)    __attribute__((weak, alias("Dummy_Handler")));

__attribute__((section(".vectors"), used))
const void *const exception_table[] = {
    (const void *)(&_estack),
    (const void *)Reset_Handler,
    (const void *)NMI_Handler,
    (const void *)HardFault_Handler,
    (const void *)MemManage_Handler,    /* 4  ARMv7-M */
    (const void *)BusFault_Handler,     /* 5 */
    (const void *)UsageFault_Handler,   /* 6 */
    0, 0, 0, 0,                         /* 7..10 reserved */
    (const void *)SVC_Handler,          /* 11 */
    0, 0,                               /* 12,13 */
    (const void *)PendSV_Handler,       /* 14 */
    (const void *)SysTick_Handler,      /* 15 */
};

void Reset_Handler(void)
{
    SCB->VTOR = ((uint32_t)&_sfixed) & SCB_VTOR_TBLOFF_Msk;

    uint32_t *src = &_etext;
    for (uint32_t *dst = &_srelocate; dst < &_erelocate; ) *dst++ = *src++;
    for (uint32_t *bss = &_szero; bss < &_ezero; ) *bss++ = 0u;

    bl_main();
    while (1) {}
}

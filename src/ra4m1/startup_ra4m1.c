/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file startup_ra4m1.c
 * \brief Cortex-M4F startup for the Renesas RA4M1 (R7FA4M1AB, Arduino UNO R4 MCU):
 *        vector table, Reset_Handler, C runtime init, VTOR relocation, then
 *        bl_main(). ARMv7-M exception layout (MemManage/Bus/Usage faults), same as
 *        the SAM3X/STM32F4/TM4C123/nRF52840 ports. Linker symbols come from
 *        src/linker/ra4m1_bootzone.ld.
 *
 *        RA parts latch an Option-Setting Memory (OFS0 @0x400, OFS1 @0x404, ID code
 *        @0x408..0x440) at reset to configure the watchdogs/LVD. We emit an .ofs
 *        section of all-ones (the erased default) so the IWDT/WDT auto-start stays
 *        OFF and the polled bootloader is never reset out from under itself. The
 *        linker script pins this section at flash address 0x400.
 */
#include "mcu.h"
#include "bl_app.h"

extern uint32_t _sfixed, _etext, _srelocate, _erelocate, _szero, _ezero, _estack;

/* Renesas Option-Setting Memory: OFS0, OFS1, then the 16-byte ID code area.
 * 0xFFFFFFFF = factory-erased default -> IWDT/WDT auto-start disabled, no ID lock.
 * TODO HW: tune OFS0/OFS1 here if a specific reset configuration is required. */
__attribute__((section(".ofs"), used))
const uint32_t ra4m1_ofs[6] = {
    0xFFFFFFFFu,   /* OFS0  @0x400: IWDT/WDT auto-start OFF (erased default)     */
    0xFFFFFFFFu,   /* OFS1  @0x404: VDSEL/LVD/HOCO at erased default            */
    0xFFFFFFFFu,   /* ID code @0x408                                            */
    0xFFFFFFFFu,   /* ID code @0x40C                                            */
    0xFFFFFFFFu,   /* ID code @0x410                                            */
    0xFFFFFFFFu,   /* ID code @0x414                                            */
};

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

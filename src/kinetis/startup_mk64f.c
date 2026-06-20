/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file startup_mk64f.c
 * \brief Cortex-M4 startup for NXP/Freescale Kinetis MK64FN1M0. Two Kinetis-specific
 *        obligations handled here that no other port needs:
 *
 *   1. WATCHDOG: the WDOG is enabled out of reset and must be reconfigured within a
 *      256 bus-cycle window or it resets the chip. Reset_Handler disables it FIRST,
 *      before the C runtime init, via the 0xC520/0xD928 unlock sequence.
 *   2. FLASH CONFIGURATION FIELD: 16 bytes at flash offset 0x400 (backdoor key,
 *      FPROT, FSEC, FOPT). FSEC = 0xFE keeps the device UNSECURED; a wrong value can
 *      brick/lock the part. Emitted into the .flash_config section, placed at 0x400
 *      by the linker.
 *
 * ARMv7-M vector table (adds MemManage/Bus/Usage faults vs the M0+ ports).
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

/* Kinetis Flash Configuration Field @ 0x400. Backdoor key (8) | FPROT (4) |
 * FSEC=0xFE (unsecured) | FOPT=0xFF | reserved (2). */
__attribute__((section(".flash_config"), used))
const uint8_t kinetis_flash_config[16] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, /* backdoor comparison key */
    0xFF, 0xFF, 0xFF, 0xFF,                         /* FPROT0..3: no protection */
    0xFE,                                           /* FSEC: unsecured, no backdoor */
    0xFF,                                           /* FOPT */
    0xFF, 0xFF                                       /* reserved */
};

static inline void watchdog_disable(void)
{
    /* Unlock sequence must be two consecutive writes with no other WDOG access
     * between them, completed within 256 bus cycles of reset. */
    WDOG->UNLOCK = 0xC520u;
    WDOG->UNLOCK = 0xD928u;
    __DSB(); __ISB();
    WDOG->STCTRLH &= (uint16_t)~WDOG_STCTRLH_WDOGEN_MASK;
}

void Reset_Handler(void)
{
    watchdog_disable();                 /* must be first */

    SCB->VTOR = ((uint32_t)&_sfixed) & SCB_VTOR_TBLOFF_Msk;

    uint32_t *src = &_etext;
    for (uint32_t *dst = &_srelocate; dst < &_erelocate; ) *dst++ = *src++;
    for (uint32_t *bss = &_szero; bss < &_ezero; ) *bss++ = 0u;

    bl_main();
    while (1) {}
}

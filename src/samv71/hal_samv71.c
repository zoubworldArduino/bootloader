/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file hal_samv71.c
 * \brief SAMV71Q21B implementation of the driver-layer common API (hal.h). Cortex-M7
 *        (ARMv7E-M). Clock via PMC (12 MHz fast RC), LED on PIOA/PA23, flash via the
 *        single EEFC controller, jump-to-app with VTOR relocation. For a bootloader
 *        the M7 L1 caches and TCM are left disabled (default after reset) — no cache
 *        maintenance is needed, keeping the port identical in shape to the SAM3X M3.
 */
#include "mcu.h"
#include "hal.h"
#include "config.h"
#include "driver_eefc_samv71.h"

static const hal_memmap_t k_mm = {
    .flash_base = IFLASH_ADDR,
    .flash_size = IFLASH_SIZE,
    .app_base   = BL_APP_BASE,
    .page_size  = IFLASH_PAGE_SIZE,
    .erase_size = IFLASH_PAGE_SIZE,
    .bl_size    = BL_REGION_SIZE,
};

const hal_memmap_t *hal_memmap(void) { return &k_mm; }

void hal_clock_init(void)
{
    WDT->WDT_MR = WDT_MR_WDDIS;                    /* disable watchdog */

    /* 12 MHz internal fast RC as main clock -> MCK. */
    PMC->CKGR_MOR = CKGR_MOR_KEY_PASSWD | CKGR_MOR_MOSCRCF_12_MHz | CKGR_MOR_MOSCRCEN;
    while (!(PMC->PMC_SR & PMC_SR_MOSCRCS)) { }
    PMC->PMC_MCKR = (PMC->PMC_MCKR & ~PMC_MCKR_CSS_Msk) | PMC_MCKR_CSS_MAIN_CLK;
    while (!(PMC->PMC_SR & PMC_SR_MCKRDY)) { }

    /* Peripheral clocks: UART0, PIOA (UART pins + LED). */
    PMC->PMC_PCER0 = (1u << ID_UART0) | (1u << ID_PIOA);

    eefc_samv71_init();

    PIOA->PIO_PER = PIO_PA23;                      /* LED PA23 as GPIO output */
    PIOA->PIO_OER = PIO_PA23;
}

bl_status_t hal_flash_erase(bl_addr_t a, uint32_t n) { return eefc_samv71_erase(a, n); }
bl_status_t hal_flash_write(bl_addr_t a, const uint8_t *d, uint32_t n) { return eefc_samv71_write(a, d, n); }
bl_status_t hal_flash_read (bl_addr_t a, uint8_t *d, uint32_t n) { return eefc_samv71_read(a, d, n); }

void hal_led(bool on) { if (on) PIOA->PIO_SODR = PIO_PA23; else PIOA->PIO_CODR = PIO_PA23; }
void hal_reset(void)  { NVIC_SystemReset(); }

bool hal_entry_trigger(void)
{
    uint32_t app_reset = *(volatile uint32_t *)(k_mm.app_base + 4u);
    return app_reset == 0xFFFFFFFFu;               /* stay if no valid app */
}

void hal_jump_to_app(bl_addr_t app_base)
{
    uint32_t msp = *(volatile uint32_t *)(app_base);
    uint32_t rst = *(volatile uint32_t *)(app_base + 4u);
    __disable_irq();
    SCB->VTOR = app_base & SCB_VTOR_TBLOFF_Msk;
    __set_MSP(msp);
    __DSB(); __ISB();
    ((void (*)(void))rst)();
    while (1) {}
}

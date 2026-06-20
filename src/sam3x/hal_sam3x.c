/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file hal_sam3x.c
 * \brief SAM3X8E implementation of the driver-layer common API (hal.h). Cortex-M3.
 *        Clock via PMC (12 MHz fast RC), LED on PIOB/PB27 (Arduino Due D13), flash
 *        via EEFC, jump-to-app with VTOR relocation.
 */
#include "mcu.h"
#include "hal.h"
#include "config.h"
#include "driver_efc_sam3x.h"

static const hal_memmap_t k_mm = {
    .flash_base = IFLASH0_ADDR,
    .flash_size = IFLASH0_SIZE,
    .app_base   = BL_APP_BASE,
    .page_size  = IFLASH0_PAGE_SIZE,
    .erase_size = IFLASH0_PAGE_SIZE,
    .bl_size    = BL_REGION_SIZE,
};

const hal_memmap_t *hal_memmap(void) { return &k_mm; }

void hal_clock_init(void)
{
    WDT->WDT_MR = WDT_MR_WDDIS;                    /* disable watchdog */

    /* 12 MHz internal fast RC as main clock → MCK. */
    PMC->CKGR_MOR = CKGR_MOR_KEY(0x37u) | CKGR_MOR_MOSCRCF_12_MHz | CKGR_MOR_MOSCRCEN;
    while (!(PMC->PMC_SR & PMC_SR_MOSCRCS)) { }
    PMC->PMC_MCKR = (PMC->PMC_MCKR & ~PMC_MCKR_CSS_Msk) | PMC_MCKR_CSS_MAIN_CLK;
    while (!(PMC->PMC_SR & PMC_SR_MCKRDY)) { }

    /* Peripheral clocks: UART, PIOA (UART pins), PIOB (LED). */
    PMC->PMC_PCER0 = (1u << ID_UART) | (1u << ID_PIOA) | (1u << ID_PIOB);

    efc_sam3x_init();

    PIOB->PIO_PER = PIO_PB27;                      /* LED PB27 as GPIO output */
    PIOB->PIO_OER = PIO_PB27;
}

bl_status_t hal_flash_erase(bl_addr_t a, uint32_t n) { return efc_sam3x_erase(a, n); }
bl_status_t hal_flash_write(bl_addr_t a, const uint8_t *d, uint32_t n) { return efc_sam3x_write(a, d, n); }
bl_status_t hal_flash_read (bl_addr_t a, uint8_t *d, uint32_t n) { return efc_sam3x_read(a, d, n); }

void hal_led(bool on) { if (on) PIOB->PIO_SODR = PIO_PB27; else PIOB->PIO_CODR = PIO_PB27; }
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

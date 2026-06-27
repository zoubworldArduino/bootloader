/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file hal_saml11.c
 * \brief ATSAML11 driver-layer API (layer A). Wires the FLAT SAML11 NVMCTRL/PORT/
 *        clock drivers behind the MCU-independent hal_* contract. Cortex-M23
 *        (ARMv8-M baseline): VTOR-based app jump, NVIC_SystemReset, NVMCTRL flash.
 *
 * TrustZone is ignored: the device boots Secure and the bootloader runs Secure with
 * full access; no SAU/IDAU is programmed and no NS callable veneer is emitted.
 */
#include "mcu.h"
#include "hal.h"
#include "config.h"
#include "driver_clock_saml11.h"
#include "driver_nvmctrl_U2802.h"
#include "driver_port_saml11.h"

static const hal_memmap_t k_memmap = {
    .flash_base = SAML11_FLASH_BASE,
    .flash_size = SAML11_FLASH_SIZE,
    .app_base   = BL_APP_BASE,
    .page_size  = NVMCTRL_U2802_PAGE_SIZE,
    .erase_size = NVMCTRL_U2802_ROW_SIZE,
    .bl_size    = BL_REGION_SIZE,
};

const hal_memmap_t *hal_memmap(void) { return &k_memmap; }

void hal_clock_init(void)
{
    clock_saml11_init();
    nvmctrl_u2802_init();
    port_saml11_set_dir(BL_LED_PIN, PORT_OUT);
}

bl_status_t hal_flash_erase(bl_addr_t a, uint32_t n) { return nvmctrl_u2802_erase_row(a, n); }
bl_status_t hal_flash_write(bl_addr_t a, const uint8_t *d, uint32_t n) { return nvmctrl_u2802_write_page(a, d, n); }
bl_status_t hal_flash_read (bl_addr_t a, uint8_t *d, uint32_t n) { return nvmctrl_u2802_read(a, d, n); }

void hal_led(bool on) { port_saml11_write(BL_LED_PIN, on); }
void hal_reset(void)  { NVIC_SystemReset(); }

bool hal_entry_trigger(void)
{
    /* Stay in the bootloader when no valid app is programmed (blank reset vector). */
    uint32_t app_reset = *(volatile uint32_t *)(k_memmap.app_base + 4u);
    return app_reset == 0xFFFFFFFFu;
}

void hal_jump_to_app(bl_addr_t app_base)
{
    uint32_t msp = *(volatile uint32_t *)(app_base);
    uint32_t rst = *(volatile uint32_t *)(app_base + 4u);
    __disable_irq();
    SCB->VTOR = app_base & SCB_VTOR_TBLOFF_Msk;   /* ARMv8-M baseline has VTOR */
    __set_MSP(msp);
    __DSB(); __ISB();
    ((void (*)(void))rst)();
    while (1) {}
}

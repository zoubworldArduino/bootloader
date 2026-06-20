/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file hal_samd20.c
 * \brief ATSAMD20 implementation of the driver-layer common API (hal.h).
 *
 * Binds the generic HAL contract to the SAMD20 IP drivers and implements the
 * Cortex-M0+ jump-to-application sequence.
 */
#include "samd20j18.h"
#include "hal.h"
#include "config.h"
#include "driver_gclk_U2102.h"
#include "driver_nvmctrl_U2207.h"
#include "driver_port_U2210.h"

static const hal_memmap_t k_memmap = {
    .flash_base = 0x00000000u,
    .flash_size = 256u * 1024u,
    .app_base   = BL_APP_BASE,
    .page_size  = NVMCTRL_U2207_PAGE_SIZE,
    .erase_size = NVMCTRL_U2207_ROW_SIZE,
    .bl_size    = BL_REGION_SIZE,
};

const hal_memmap_t *hal_memmap(void) { return &k_memmap; }

void hal_clock_init(void)
{
    gclk_u2102_init_8mhz();
    nvmctrl_u2207_init();
    port_u2210_set_dir(BL_LED_PIN, PORT_OUT);
}

bl_status_t hal_flash_erase(bl_addr_t a, uint32_t n) { return nvmctrl_u2207_erase_row(a, n); }
bl_status_t hal_flash_write(bl_addr_t a, const uint8_t *d, uint32_t n) { return nvmctrl_u2207_write_page(a, d, n); }
bl_status_t hal_flash_read (bl_addr_t a, uint8_t *d, uint32_t n) { return nvmctrl_u2207_read(a, d, n); }

void hal_led(bool on) { port_u2210_write(BL_LED_PIN, on); }
void hal_reset(void)  { NVIC_SystemReset(); }

bool hal_entry_trigger(void)
{
    /* Stay in the bootloader if there is no valid application yet (reset vector
     * still erased). A GPIO/double-tap trigger can be added later. */
    uint32_t app_reset = *(volatile uint32_t *)(k_memmap.app_base + 4u);
    if (app_reset == 0xFFFFFFFFu) return true;
#ifdef BL_FORCE_STAY
    return true;
#else
    return false;
#endif
}

void hal_jump_to_app(bl_addr_t app_base)
{
    uint32_t msp = *(volatile uint32_t *)(app_base);
    uint32_t rst = *(volatile uint32_t *)(app_base + 4u);

    __disable_irq();
    SCB->VTOR = app_base & SCB_VTOR_TBLOFF_Msk;
    __set_MSP(msp);
    __DSB();
    __ISB();
    ((void (*)(void))rst)();
    while (1) {}
}

/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file hal_same54.c
 * \brief SAME54 driver-layer API (Cortex-M4F). The SAME54 is a near-clone of the
 *        SAME51: SAME flash IP (NVMCTRL U2409, 8 KB block erase / 512 B page write),
 *        SAME PORT (U2210), SAME GCLK/MCLK clocking. It only adds SERCOM6/7 and more
 *        pins. So this HAL reuses the SAME51 clock + U2409 NVMCTRL + SAMD PORT
 *        drivers verbatim and only carries the SAME54 SERCOM table (0..7). 1 MB
 *        flash / 256 KB RAM, VTOR-based jump.
 */
#include "mcu.h"
#include "hal.h"
#include "config.h"
#include "driver_clock_same51.h"
#include "driver_nvmctrl_U2409.h"
#include "driver_port_U2210.h"

static const hal_memmap_t k_memmap = {
    .flash_base = 0x00000000u,
    .flash_size = 1024u * 1024u,
    .app_base   = BL_APP_BASE,
    .page_size  = NVMCTRL_U2409_PAGE_SIZE,
    .erase_size = NVMCTRL_U2409_BLOCK_SIZE,
    .bl_size    = BL_REGION_SIZE,
};

const hal_memmap_t *hal_memmap(void) { return &k_memmap; }

void hal_clock_init(void)
{
    clock_same51_init();
    nvmctrl_u2409_init();
    port_u2210_set_dir(BL_LED_PIN, PORT_OUT);
}

bl_status_t hal_flash_erase(bl_addr_t a, uint32_t n) { return nvmctrl_u2409_erase_block(a, n); }
bl_status_t hal_flash_write(bl_addr_t a, const uint8_t *d, uint32_t n) { return nvmctrl_u2409_write_page(a, d, n); }
bl_status_t hal_flash_read (bl_addr_t a, uint8_t *d, uint32_t n) { return nvmctrl_u2409_read(a, d, n); }

void hal_led(bool on) { port_u2210_write(BL_LED_PIN, on); }
void hal_reset(void)  { NVIC_SystemReset(); }

bool hal_entry_trigger(void)
{
    uint32_t app_reset = *(volatile uint32_t *)(k_memmap.app_base + 4u);
    return app_reset == 0xFFFFFFFFu;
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

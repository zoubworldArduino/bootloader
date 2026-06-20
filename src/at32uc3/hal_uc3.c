/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file hal_uc3.c
 * \brief AT32UC3 (AVR32) driver-layer API. FLASHC flash, GPIO LED, USART. No VTOR;
 *        jump = branch to the application's entry. UNVERIFIED (see src/at32uc3/README).
 */
#include "uc3_regs.h"
#include "hal.h"
#include "config.h"
#include "driver_flashc_uc3.h"
#include "driver_gpio_uc3.h"

static const hal_memmap_t k_mm = {
    .flash_base = UC3_IFLASH_ADDR,
    .flash_size = UC3_IFLASH_SIZE,
    .app_base   = BL_APP_BASE,
    .page_size  = UC3_FLASH_PAGE_SIZE,
    .erase_size = UC3_FLASH_PAGE_SIZE,
    .bl_size    = BL_REGION_SIZE,
};

const hal_memmap_t *hal_memmap(void) { return &k_mm; }

void hal_clock_init(void)
{
    /* TODO: configure the Power Manager (PM) clock tree for BL_UART_MCK. */
    flashc_uc3_init();
    uc3_led_init();
}

bl_status_t hal_flash_erase(bl_addr_t a, uint32_t n) { return flashc_uc3_erase(a, n); }
bl_status_t hal_flash_write(bl_addr_t a, const uint8_t *d, uint32_t n) { return flashc_uc3_write(a, d, n); }
bl_status_t hal_flash_read (bl_addr_t a, uint8_t *d, uint32_t n) { return flashc_uc3_read(a, d, n); }

void hal_led(bool on) { uc3_led(on); }
void hal_reset(void)  { for (;;) { } }   /* TODO: watchdog/RESET via WDT or RC_RCAUSE */

bool hal_entry_trigger(void)
{
    return *(volatile uint32_t *)(k_mm.app_base) == 0xFFFFFFFFu;   /* no app */
}

void hal_jump_to_app(bl_addr_t app_base)
{
    /* AVR32: no vector relocation; branch to the application entry. */
    ((void (*)(void))(uintptr_t)app_base)();
    for (;;) { }
}

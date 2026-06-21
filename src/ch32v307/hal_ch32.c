/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file hal_ch32.c \brief CH32V307 (WCH, RISC-V RV32IMAFC Qingke V4F) driver-layer API.
 *  No VTOR; jump = call the application entry. WCH FPEC-clone flash, GPIOA LED.
 *  Runs on the IRC8M reset clock. UNVERIFIED regs; build is toolchain-verified. */
#include "mcu.h"
#include "hal.h"
#include "config.h"
#include "driver_flash_ch32.h"

static const hal_memmap_t k_mm = {
    .flash_base = CH32_FLASH_ADDR,
    .flash_size = CH32_FLASH_SIZE,
    .app_base   = BL_APP_BASE,
    .page_size  = CH32_PAGE_SIZE,
    .erase_size = CH32_PAGE_SIZE,
    .bl_size    = BL_REGION_SIZE,
};

const hal_memmap_t *hal_memmap(void) { return &k_mm; }

void hal_clock_init(void)
{
    RCC_APB2PCENR |= RCC_APB2PCENR_IOPAEN;
    ch32_flash_init();
}

bl_status_t hal_flash_erase(bl_addr_t a, uint32_t n) { return ch32_flash_erase(a, n); }
bl_status_t hal_flash_write(bl_addr_t a, const uint8_t *d, uint32_t n) { return ch32_flash_write(a, d, n); }
bl_status_t hal_flash_read (bl_addr_t a, uint8_t *d, uint32_t n) { return ch32_flash_read(a, d, n); }

/* LED on PA1 (config). BSHR: write 1<<pin to set, 1<<(pin+16) to reset. */
void hal_led(bool on) { GPIOA_BSHR = on ? (1u << BL_LED_PIN) : (1u << (BL_LED_PIN + 16)); }
void hal_reset(void)  { for (;;) { } }   /* TODO: CH32 PFIC software reset */

bool hal_entry_trigger(void)
{
    return *(volatile uint32_t *)(k_mm.app_base) == 0xFFFFFFFFu;
}

void hal_jump_to_app(bl_addr_t app_base)
{
    ((void (*)(void))(uintptr_t)app_base)();
    for (;;) { }
}

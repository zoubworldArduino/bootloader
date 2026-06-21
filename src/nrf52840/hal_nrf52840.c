/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file hal_nrf52840.c
 * \brief nRF52840 driver-layer API (Nordic vendor). Cortex-M4F running on the 64 MHz
 *        internal RC clock available at reset (no clock setup needed for a polled
 *        UART bootloader); NVMC flash; LED on a P0 pin; VTOR jump-to-app.
 */
#include "mcu.h"
#include "hal.h"
#include "config.h"
#include "driver_flash_nrf52840.h"

static const hal_memmap_t k_mm = {
    .flash_base = 0x00000000u,
    .flash_size = 1024u * 1024u,        /* 1 MB internal flash               */
    .app_base   = BL_APP_BASE,
    .page_size  = 4u,                   /* NVMC word program granularity     */
    .erase_size = 4096u,                /* NVMC page                         */
    .bl_size    = BL_REGION_SIZE,
};

const hal_memmap_t *hal_memmap(void) { return &k_mm; }

void hal_clock_init(void)
{
    /* The HFINT 64 MHz RC clock is active at reset; UART works off it directly.
     * Configure the LED pin as an output (active-low on the nRF52840 DK). */
    P0_PIN_CNF(BL_LED_PIN) = 1u;        /* DIR=output, input buffer disconnect */
    P0_DIRSET = (1u << BL_LED_PIN);
    P0_OUTSET = (1u << BL_LED_PIN);     /* LED off (active-low)                */
    nrf52840_flash_init();
}

bl_status_t hal_flash_erase(bl_addr_t a, uint32_t n) { return nrf52840_flash_erase(a, n); }
bl_status_t hal_flash_write(bl_addr_t a, const uint8_t *d, uint32_t n) { return nrf52840_flash_write(a, d, n); }
bl_status_t hal_flash_read (bl_addr_t a, uint8_t *d, uint32_t n) { return nrf52840_flash_read(a, d, n); }

/* nRF52840 DK LEDs are active-low: drive the pin low to light it. */
void hal_led(bool on) { if (on) P0_OUTCLR = (1u << BL_LED_PIN); else P0_OUTSET = (1u << BL_LED_PIN); }
void hal_reset(void)  { NVIC_SystemReset(); }

bool hal_entry_trigger(void)
{
    return *(volatile uint32_t *)(k_mm.app_base + 4u) == 0xFFFFFFFFu;
}

void hal_jump_to_app(bl_addr_t app_base)
{
    uint32_t msp = *(volatile uint32_t *)(app_base);
    uint32_t rst = *(volatile uint32_t *)(app_base + 4u);
    __disable_irq();
    SCB->VTOR = app_base;
    __set_MSP(msp);
    __DSB(); __ISB();
    ((void (*)(void))rst)();
    while (1) {}
}

/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file hal_stm32f4.c
 * \brief STM32F405/F407 driver-layer API (ST vendor). Cortex-M4, runs on the HSI
 *        16 MHz reset clock; FPEC flash; LED on a config pin; VTOR jump-to-app.
 */
#include "mcu.h"
#include "hal.h"
#include "config.h"
#include "driver_flash_stm32f4.h"

static const hal_memmap_t k_mm = {
    .flash_base = 0x08000000u,
    .flash_size = 1024u * 1024u,
    .app_base   = BL_APP_BASE,
    .page_size  = 256u,
    .erase_size = 0x4000u,           /* smallest sector (16 KB) */
    .bl_size    = BL_REGION_SIZE,
};

const hal_memmap_t *hal_memmap(void) { return &k_mm; }

void hal_clock_init(void)
{
    /* HSI 16 MHz is the reset clock; just enable the LED port + unlock flash. */
    RCC->AHB1ENR |= BL_LED_RCC_EN;
    BL_LED_GPIO->MODER &= ~(3u << (2 * BL_LED_PIN));
    BL_LED_GPIO->MODER |=  (1u << (2 * BL_LED_PIN));     /* output */
    stm32f4_flash_init();
}

bl_status_t hal_flash_erase(bl_addr_t a, uint32_t n) { return stm32f4_flash_erase(a, n); }
bl_status_t hal_flash_write(bl_addr_t a, const uint8_t *d, uint32_t n) { return stm32f4_flash_write(a, d, n); }
bl_status_t hal_flash_read (bl_addr_t a, uint8_t *d, uint32_t n) { return stm32f4_flash_read(a, d, n); }

void hal_led(bool on) { BL_LED_GPIO->BSRR = on ? (1u << BL_LED_PIN) : (1u << (BL_LED_PIN + 16)); }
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

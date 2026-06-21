/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file hal_stm32g4.c
 * \brief STM32G431 driver-layer API (ST vendor, 3rd ST family after F4/F1).
 *        Cortex-M4F, runs on the HSI16 16 MHz reset clock; G4 FPEC flash (2 KB
 *        page erase via CR.PNB, double-word program); LED on PA5 (Nucleo-G431);
 *        VTOR jump-to-app (ARMv7-M, like the F4/F1 siblings).
 */
#include "mcu.h"
#include "hal.h"
#include "config.h"
#include "driver_flash_stm32g4.h"

static const hal_memmap_t k_mm = {
    .flash_base = STM32G4_FLASH_BASE,
    .flash_size = STM32G4_FLASH_SIZE,
    .app_base   = BL_APP_BASE,
    .page_size  = STM32G4_PAGE_SIZE,
    .erase_size = STM32G4_PAGE_SIZE,     /* 2 KB page erase */
    .bl_size    = BL_REGION_SIZE,
};

const hal_memmap_t *hal_memmap(void) { return &k_mm; }

void hal_clock_init(void)
{
    /* HSI16 16 MHz is the reset clock; enable the LED port + unlock flash.
     * LED on PA(BL_LED_PIN): MODER=0b01 (output), push-pull (OTYPER default). */
    RCC_AHB2ENR |= RCC_AHB2ENR_GPIOAEN;
    GPIOA_MODER &= ~(3u << (2 * BL_LED_PIN));
    GPIOA_MODER |=  (1u << (2 * BL_LED_PIN));       /* output */
    stm32g4_flash_init();
}

bl_status_t hal_flash_erase(bl_addr_t a, uint32_t n) { return stm32g4_flash_erase(a, n); }
bl_status_t hal_flash_write(bl_addr_t a, const uint8_t *d, uint32_t n) { return stm32g4_flash_write(a, d, n); }
bl_status_t hal_flash_read (bl_addr_t a, uint8_t *d, uint32_t n) { return stm32g4_flash_read(a, d, n); }

/* BSRR: write 1<<pin to set, 1<<(pin+16) to reset. */
void hal_led(bool on) { GPIOA_BSRR = on ? (1u << BL_LED_PIN) : (1u << (BL_LED_PIN + 16)); }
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

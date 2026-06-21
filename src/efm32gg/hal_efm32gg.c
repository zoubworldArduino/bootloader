/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file hal_efm32gg.c
 * \brief EFM32GG990F1024 driver-layer API (Silicon Labs "Giant Gecko" — new ARM
 *        vendor). Cortex-M3, runs on the HFRCO 14 MHz reset clock; MSC flash;
 *        LED on a config GPIO pin; VTOR jump-to-app (ARMv7-M).
 */
#include "mcu.h"
#include "hal.h"
#include "config.h"
#include "driver_flash_efm32gg.h"

static const hal_memmap_t k_mm = {
    .flash_base = EFM32GG_FLASH_BASE,
    .flash_size = 1024u * 1024u,        /* 1 MB                              */
    .app_base   = BL_APP_BASE,
    .page_size  = EFM32GG_PAGE_SIZE,    /* MSC word program, 4 KB page erase */
    .erase_size = EFM32GG_PAGE_SIZE,    /* 4 KB page                          */
    .bl_size    = BL_REGION_SIZE,
};

const hal_memmap_t *hal_memmap(void) { return &k_mm; }

void hal_clock_init(void)
{
    /* HFRCO 14 MHz is the reset clock; just gate GPIO on for the LED and unlock
     * the MSC flash controller. */
    CMU_HFPERCLKEN0 |= CMU_HFPERCLKEN0_GPIO;
#if BL_LED_PIN < 8
    GPIO_Px_MODEL(BL_LED_PORT) =
        (GPIO_Px_MODEL(BL_LED_PORT) & ~(0xFu << (4u * BL_LED_PIN)))
        | (GPIO_MODE_PUSHPULL << (4u * BL_LED_PIN));
#else
    GPIO_Px_MODEH(BL_LED_PORT) =
        (GPIO_Px_MODEH(BL_LED_PORT) & ~(0xFu << (4u * (BL_LED_PIN - 8u))))
        | (GPIO_MODE_PUSHPULL << (4u * (BL_LED_PIN - 8u)));
#endif
    efm32gg_flash_init();
}

bl_status_t hal_flash_erase(bl_addr_t a, uint32_t n) { return efm32gg_flash_erase(a, n); }
bl_status_t hal_flash_write(bl_addr_t a, const uint8_t *d, uint32_t n) { return efm32gg_flash_write(a, d, n); }
bl_status_t hal_flash_read (bl_addr_t a, uint8_t *d, uint32_t n) { return efm32gg_flash_read(a, d, n); }

void hal_led(bool on)
{
    if (on) GPIO_Px_DOUTSET(BL_LED_PORT) = (1u << BL_LED_PIN);
    else    GPIO_Px_DOUTCLR(BL_LED_PORT) = (1u << BL_LED_PIN);
}

void hal_reset(void) { NVIC_SystemReset(); }

bool hal_entry_trigger(void)
{
    /* Stay in the bootloader when the app's reset vector is blank (no app). */
    return *(volatile uint32_t *)(uintptr_t)(k_mm.app_base + 4u) == 0xFFFFFFFFu;
}

void hal_jump_to_app(bl_addr_t app_base)
{
    uint32_t msp = *(volatile uint32_t *)(uintptr_t)(app_base);
    uint32_t rst = *(volatile uint32_t *)(uintptr_t)(app_base + 4u);
    __disable_irq();
    SCB->VTOR = app_base;
    __set_MSP(msp);
    __DSB(); __ISB();
    ((void (*)(void))rst)();
    while (1) {}
}

/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file hal_tm4c123.c
 * \brief TM4C123GH6PM driver-layer API (Texas Instruments / Tiva C vendor).
 *        Cortex-M4F running on the 16 MHz PIOSC reset clock (no PLL setup needed
 *        for a polled UART bootloader); TI FMA/FMD/FMC flash controller; LED on
 *        the Launchpad PORTF RGB; VTOR jump-to-app.
 */
#include "mcu.h"
#include "hal.h"
#include "config.h"
#include "driver_flash_tm4c123.h"

static const hal_memmap_t k_mm = {
    .flash_base = 0x00000000u,
    .flash_size = 256u * 1024u,         /* 256 KB internal flash              */
    .app_base   = BL_APP_BASE,
    .page_size  = 4u,                   /* FMA/FMD word program granularity   */
    .erase_size = 1024u,                /* FMC page erase = 1 KB              */
    .bl_size    = BL_REGION_SIZE,
};

const hal_memmap_t *hal_memmap(void) { return &k_mm; }

void hal_clock_init(void)
{
    /* PIOSC 16 MHz is the reset clock; the polled UART runs off it directly.
     * Enable PORTF run-mode clock and configure the LED pin as a digital output
     * (Launchpad RGB LED, active-high on PF1/PF2/PF3). */
    SYSCTL_RCGCGPIO |= SYSCTL_RCGCGPIO_R5;
    while (!(SYSCTL_PRGPIO & SYSCTL_RCGCGPIO_R5)) { }    /* wait clock ready    */

    GPIO_DIR(GPIOF_BASE)  |=  (1u << BL_LED_PIN);
    GPIO_AFSEL(GPIOF_BASE) &= ~(1u << BL_LED_PIN);       /* GPIO, not alt func  */
    GPIO_DEN(GPIOF_BASE)  |=  (1u << BL_LED_PIN);        /* digital enable      */
    GPIO_DATA(GPIOF_BASE) &= ~(1u << BL_LED_PIN);        /* LED off             */

    tm4c123_flash_init();
}

bl_status_t hal_flash_erase(bl_addr_t a, uint32_t n) { return tm4c123_flash_erase(a, n); }
bl_status_t hal_flash_write(bl_addr_t a, const uint8_t *d, uint32_t n) { return tm4c123_flash_write(a, d, n); }
bl_status_t hal_flash_read (bl_addr_t a, uint8_t *d, uint32_t n) { return tm4c123_flash_read(a, d, n); }

/* TM4C123 Launchpad RGB LED is active-high: drive the pin high to light it. */
void hal_led(bool on)
{
    if (on) GPIO_DATA(GPIOF_BASE) |=  (1u << BL_LED_PIN);
    else    GPIO_DATA(GPIOF_BASE) &= ~(1u << BL_LED_PIN);
}

void hal_reset(void) { NVIC_SystemReset(); }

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

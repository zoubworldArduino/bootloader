/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file hal_rp2040.c
 * \brief RP2040 (Raspberry Pi, dual Cortex-M0+) driver-layer API. Only core 0 is
 *        used. Flash is EXTERNAL QSPI executed in place (XIP) at 0x10000000; the
 *        first 256 bytes are the boot2 stage-2 loader, the app starts at +0x100.
 *        Self-programming goes through the bootrom flash functions (see
 *        driver_flash_rp2040.c). LED is the on-board Pico LED on GPIO25.
 */
#include "mcu.h"
#include "hal.h"
#include "config.h"
#include "driver_flash_rp2040.h"

static const hal_memmap_t k_mm = {
    .flash_base = RP2040_XIP_BASE,       /* 0x10000000 XIP base               */
    .flash_size = BL_FLASH_SIZE,         /* board flash (config.h)            */
    .app_base   = BL_APP_BASE,           /* after boot2 + bootloader region   */
    .page_size  = BL_FLASH_PAGE,         /* 256-byte program page             */
    .erase_size = BL_FLASH_SECTOR,       /* 4 KB erase sector                 */
    .bl_size    = BL_REGION_SIZE,
};

const hal_memmap_t *hal_memmap(void) { return &k_mm; }

void hal_clock_init(void)
{
    /* The bootrom already brought the ring oscillator up and ran boot2/XIP, so
     * the core is clocked. We only release the peripherals the bootloader uses
     * (UART/IO/PADS) from reset; that is done in the UART driver init. Flash ROM
     * function pointers are resolved here. A full clock tree (XOSC + PLL_SYS to
     * 125 MHz, PLL_USB, clk_peri) is a HW-validation TODO. */
    rp2040_flash_init();

    /* LED pad: SIO output on GPIO25 (Pico on-board LED). */
    RESETS_RESET &= ~(RESETS_IO_BANK0 | RESETS_PADS_BANK0);
    while ((RESETS_RESET_DONE & (RESETS_IO_BANK0 | RESETS_PADS_BANK0))
           != (RESETS_IO_BANK0 | RESETS_PADS_BANK0)) { }
    PADS_BANK0_GPIO(BL_LED_PIN) &= ~PADS_OD;
    IO_BANK0_GPIO_CTRL(BL_LED_PIN) = IO_FUNC_SIO;
    SIO_GPIO_OE_SET = (1u << BL_LED_PIN);
}

bl_status_t hal_flash_erase(bl_addr_t a, uint32_t n) { return rp2040_flash_erase(a, n); }
bl_status_t hal_flash_write(bl_addr_t a, const uint8_t *d, uint32_t n) { return rp2040_flash_write(a, d, n); }
bl_status_t hal_flash_read (bl_addr_t a, uint8_t *d, uint32_t n) { return rp2040_flash_read(a, d, n); }

void hal_led(bool on)
{
    if (on) SIO_GPIO_OUT_SET = (1u << BL_LED_PIN);
    else    SIO_GPIO_OUT_CLR = (1u << BL_LED_PIN);
}

void hal_reset(void) { NVIC_SystemReset(); }

bool hal_entry_trigger(void)
{
    /* Stay in the bootloader if the app's reset vector is blank. The vector
     * table lives at app_base (after boot2's 0x100 offset is already baked into
     * BL_APP_BASE). word[0]=MSP, word[1]=reset. */
    return *(volatile uint32_t *)(k_mm.app_base + 4u) == 0xFFFFFFFFu;
}

void hal_jump_to_app(bl_addr_t app_base)
{
    uint32_t msp = *(volatile uint32_t *)(app_base);
    uint32_t rst = *(volatile uint32_t *)(app_base + 4u);
    __disable_irq();
    SCB->VTOR = app_base;            /* RP2040 M0+ has VTOR */
    __set_MSP(msp);
    __DSB(); __ISB();
    ((void (*)(void))rst)();
    while (1) {}
}

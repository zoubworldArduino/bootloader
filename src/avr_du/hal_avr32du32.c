/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file hal_avr32du32.c
 * \brief AVR32DU32 (modern AVR Dx, USB) implementation of hal.h. Harvard 8-bit, no
 *        VTOR. Unlike classic ATmega (boot section at TOP, app at 0x0000), AVR Dx put
 *        the BOOT region at the BOTTOM of flash (0x0000) and the application above it,
 *        at BL_APP_BASE. Flash self-program goes through NVMCTRL (not SPM); flash is
 *        read through the mapped window.
 */
#include "mcu.h"
#include "hal.h"
#include "config.h"
#include "driver_flash_nvmctrl_dx.h"

#define MAPPED(a)   (*(volatile uint16_t *)(MAPPED_PROGMEM_START + (uint16_t)(a)))

static const hal_memmap_t k_mm = {
    .flash_base = 0,
    .flash_size = 32u * 1024u,
    .app_base   = BL_APP_BASE,          /* application sits above the boot region */
    .page_size  = PROGMEM_PAGE_SIZE,
    .erase_size = PROGMEM_PAGE_SIZE,
    .bl_size    = BL_APP_BASE,
};

const hal_memmap_t *hal_memmap(void) { return &k_mm; }

static void led_init(void) { PORTA.DIRSET = (1u << BL_LED_BIT); PORTA.OUTSET = (1u << BL_LED_BIT); }

void hal_clock_init(void) { led_init(); avrdx_flash_init(); }   /* F_CPU fixed by fuses/build */

bl_status_t hal_flash_erase(bl_addr_t a, uint32_t n) { return avrdx_flash_erase(a, n); }
bl_status_t hal_flash_write(bl_addr_t a, const uint8_t *d, uint32_t n) { return avrdx_flash_write(a, d, n); }
bl_status_t hal_flash_read (bl_addr_t a, uint8_t *d, uint32_t n) { return avrdx_flash_read(a, d, n); }

void hal_led(bool on)
{
    if (on) PORTA.OUTCLR = (1u << BL_LED_BIT);   /* active-low LED */
    else    PORTA.OUTSET = (1u << BL_LED_BIT);
}

void hal_reset(void)
{
    CCP = CCP_IOREG_gc;
    RSTCTRL.SWRR = RSTCTRL_SWRST_bm;             /* software reset request */
    for (;;) {}
}

bool hal_entry_trigger(void)
{
    /* Stay in the bootloader if the application is absent (first word erased). */
    return MAPPED(BL_APP_BASE) == 0xFFFFu;
}

void hal_jump_to_app(bl_addr_t app_base)
{
    /* avr-gcc function pointers are word addresses; app_base is a byte address. */
    ((void (*)(void))(uint16_t)(app_base / 2u))();
    for (;;) {}
}

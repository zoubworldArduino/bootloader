/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file hal_avrxmega3.c
 * \brief Family HAL for the avrxmega3 modern-AVR 48p-1 pin-compatible group
 *        (megaAVR-0: ATmega809/1609/3209/4809 and AVR Dx: AVR32/64/128 DA/DB 48).
 *
 * These parts share the same core shape as the AVR32DU32 port (src/avr_du): Harvard
 * 8-bit, no VTOR, BOOT region at the BOTTOM of flash (0x0000), application above it at
 * BL_APP_BASE, flash read through the memory-mapped flash window, self-program through
 * NVMCTRL. Unlike the single-device avr_du HAL, every value that varies across the 13
 * devices comes from config.h / the device header, so one HAL serves the whole group:
 *
 *   BL_FLASH_SIZE   total program flash (config.h, per device)
 *   BL_APP_BASE     boot-region size / application base (config.h)
 *   PROGMEM_PAGE_SIZE / MAPPED_PROGMEM_START  (device <avr/io.h> via -mmcu)
 *
 * The actual NVMCTRL command sequence (FLPER/FLWR on Dx vs PAGEERASE/PAGEWRITE on
 * megaAVR-0) lives in a per-IP flash driver selected by the device .mk.
 */
#include "mcu.h"
#include "hal.h"
#include "config.h"
#include "driver_flash_avrxmega3.h"

#define MAPPED(a)   (*(volatile uint16_t *)(MAPPED_PROGMEM_START + (uint16_t)(a)))

static const hal_memmap_t k_mm = {
    .flash_base = 0,
    .flash_size = BL_FLASH_SIZE,
    .app_base   = BL_APP_BASE,          /* application sits above the boot region */
    .page_size  = PROGMEM_PAGE_SIZE,
    .erase_size = PROGMEM_PAGE_SIZE,
    .bl_size    = BL_APP_BASE,
};

const hal_memmap_t *hal_memmap(void) { return &k_mm; }

static void led_init(void) { PORTA.DIRSET = (1u << BL_LED_BIT); PORTA.OUTSET = (1u << BL_LED_BIT); }

void hal_clock_init(void) { led_init(); avrxmega3_flash_init(); }   /* F_CPU fixed by fuses/build */

bl_status_t hal_flash_erase(bl_addr_t a, uint32_t n) { return avrxmega3_flash_erase(a, n); }
bl_status_t hal_flash_write(bl_addr_t a, const uint8_t *d, uint32_t n) { return avrxmega3_flash_write(a, d, n); }
bl_status_t hal_flash_read (bl_addr_t a, uint8_t *d, uint32_t n) { return avrxmega3_flash_read(a, d, n); }

void hal_led(bool on)
{
    if (on) PORTA.OUTCLR = (1u << BL_LED_BIT);   /* active-low LED */
    else    PORTA.OUTSET = (1u << BL_LED_BIT);
}

/* Software-reset enable bit: named SWRST on AVR Dx, SWRE on megaAVR-0 — both 0x01. */
#ifndef RSTCTRL_SWRST_bm
#  define RSTCTRL_SWRST_bm  0x01u
#endif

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

/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file hal_avr.c
 * \brief ATmega328P implementation of the driver-layer common API (hal.h).
 *
 * Different ISA than the SAM ports: Harvard 8-bit, no VTOR, bootloader in the high
 * boot section, application at 0x0000. "Jump to app" = call address 0. The same
 * arch-agnostic core/protocol/personality run on top unchanged.
 */
#include "mcu.h"
#include <avr/pgmspace.h>
#include <avr/wdt.h>
#include "hal.h"
#include "config.h"
#include "driver_flash_spm.h"
#include "driver_gpio_avr.h"

static const hal_memmap_t k_mm = {
    .flash_base = 0,
    .flash_size = BL_APP_REGION,    /* programmable app region (below boot section) */
    .app_base   = 0,                /* AVR application lives at 0x0000 */
    .page_size  = SPM_PAGESIZE,
    .erase_size = SPM_PAGESIZE,
    .bl_size    = 0,
};

const hal_memmap_t *hal_memmap(void) { return &k_mm; }

void hal_clock_init(void) { avr_led_init(); avr_flash_init(); }   /* F_CPU is fixed by fuses */

bl_status_t hal_flash_erase(bl_addr_t a, uint32_t n) { return avr_flash_erase(a, n); }
bl_status_t hal_flash_write(bl_addr_t a, const uint8_t *d, uint32_t n) { return avr_flash_write(a, d, n); }
bl_status_t hal_flash_read (bl_addr_t a, uint8_t *d, uint32_t n) { return avr_flash_read(a, d, n); }

void hal_led(bool on) { avr_led(on); }
void hal_reset(void)  { wdt_enable(WDTO_15MS); for (;;) {} }

bool hal_entry_trigger(void)
{
    /* Stay in the bootloader if the application is absent (first word erased). */
    return pgm_read_word(0) == 0xFFFF;
}

void hal_jump_to_app(bl_addr_t app_base)
{
    (void)app_base;                 /* AVR app is always at 0x0000 */
    ((void (*)(void))0)();
    for (;;) {}
}

/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file hal_xmega.c
 * \brief ATxmega implementation of the driver-layer common API (hal.h).
 *
 * 8-bit AVR XMEGA: Harvard, no VTOR, bootloader in the high BOOT section, the
 * application at 0x0000. "Jump to app" = call address 0. Unlike classic ATmega,
 * flash self-programming goes through the NVM controller (driver_flash_nvm.c) and
 * the > 64 KB parts need FAR reads (pgm_read_*_far / NVM_ADDR2). The same
 * arch-agnostic core/protocol/personality run on top unchanged.
 */
#include "mcu.h"
#include <avr/pgmspace.h>
#include "hal.h"
#include "config.h"
#include "driver_flash_nvm.h"
#include "driver_gpio_xmega.h"

static const hal_memmap_t k_mm = {
    .flash_base = 0,
    .flash_size = BL_APP_REGION,    /* programmable app region (below BOOT section) */
    .app_base   = 0,                /* XMEGA application lives at 0x0000 */
    .page_size  = SPM_PAGESIZE,
    .erase_size = SPM_PAGESIZE,
    .bl_size    = 0,
};

const hal_memmap_t *hal_memmap(void) { return &k_mm; }

void hal_clock_init(void) { avr_led_init(); avr_flash_init(); }   /* runs on 2 MHz int. RC */

bl_status_t hal_flash_erase(bl_addr_t a, uint32_t n) { return avr_flash_erase(a, n); }
bl_status_t hal_flash_write(bl_addr_t a, const uint8_t *d, uint32_t n) { return avr_flash_write(a, d, n); }
bl_status_t hal_flash_read (bl_addr_t a, uint8_t *d, uint32_t n) { return avr_flash_read(a, d, n); }

void hal_led(bool on) { avr_led(on); }

/* XMEGA software reset: CCP-protected write of SWRST in RST.CTRL. */
void hal_reset(void)  { _PROTECTED_WRITE(RST.CTRL, RST_SWRST_bm); for (;;) {} }

bool hal_entry_trigger(void)
{
    /* Stay in the bootloader if the application is absent (first word erased).
     * FAR read so the check is identical on > 64 KB parts. */
    return pgm_read_word_far(0) == 0xFFFF;
}

void hal_jump_to_app(bl_addr_t app_base)
{
    (void)app_base;                 /* XMEGA app is always at 0x0000 */
    ((void (*)(void))0)();
    for (;;) {}
}

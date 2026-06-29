/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file hal_pic24.c
 * \brief Microchip PIC24F / PIC24H / PIC24E (16-bit) driver-layer API. NVMCON flash,
 *        PORT LED, UART1. No ARM-style vector table: reset is a GOTO at PC=0 to the
 *        startup; the app is entered by jumping to its reset GOTO. UNVERIFIED — built
 *        with XC16 but not run on silicon (see src/pic24/README.md).
 *
 * PIC24 is single-core (the dsPIC33CH sibling is dual-core); there is no slave panel
 * to manage here. Everything else mirrors the dsPIC port one-to-one.
 */
#include "pic24_regs.h"
#include "hal.h"
#include "config.h"
#include "driver_nvm_pic24.h"
#include "driver_gpio_pic24.h"

static const hal_memmap_t k_mm = {
    .flash_base = PIC24_FLASH_BASE,
    .flash_size = PIC24_FLASH_INSTR_WORDS * PIC24_FLASH_BYTES_PER_WORD,
    .app_base   = BL_APP_BASE,
    .page_size  = PIC24_FLASH_ROW_BYTES,    /* write granularity = row  */
    .erase_size = PIC24_FLASH_PAGE_BYTES,   /* erase granularity = page */
    .bl_size    = BL_REGION_SIZE,
};

const hal_memmap_t *hal_memmap(void) { return &k_mm; }

void hal_clock_init(void)
{
    /* TODO: configure the FRC/PLL clock tree (OSCCON/CLKDIV) for BL_UART_FCY. */
    nvm_pic24_init();
    pic24_led_init();
}

bl_status_t hal_flash_erase(bl_addr_t a, uint32_t n) { return nvm_pic24_erase(a, n); }
bl_status_t hal_flash_write(bl_addr_t a, const uint8_t *d, uint32_t n) { return nvm_pic24_write(a, d, n); }
bl_status_t hal_flash_read (bl_addr_t a, uint8_t *d, uint32_t n) { return nvm_pic24_read(a, d, n); }

void hal_led(bool on) { pic24_led(on); }

void hal_reset(void)
{
    /* TODO: software reset via __asm__("reset") (XC16) or a forced RCON/WDT event. */
    for (;;) { }
}

bool hal_entry_trigger(void)
{
    /*
     * Stay in the bootloader when no app is present. On PIC24 the application's first
     * instruction word at BL_APP_BASE is erased flash = 0xFFFF (phantom 0). We read
     * the 4-byte word view; all-ones low word ⇒ no app.
     */
    uint8_t w[4];
    nvm_pic24_read(k_mm.app_base, w, 4);
    return (w[0] == 0xFFu && w[1] == 0xFFu);
}

void hal_jump_to_app(bl_addr_t app_base)
{
    /*
     * PIC24 has no VTOR/vector relocation. The application is built so its reset GOTO
     * lives at BL_APP_BASE; we transfer control by calling that program address as a
     * function (a GOTO to the app's entry). Under XC16 a proper port uses an inline
     * goto/computed-goto trampoline; the C call below models the hand-off.
     */
    ((void (*)(void))(uintptr_t)app_base)();
    for (;;) { }
}

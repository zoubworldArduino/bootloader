/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file hal_dspic33ak.c
 * \brief dsPIC33AK (dsPIC33A core, NEW generation) driver-layer API: NVMCON flash,
 *        PORT LED, UART1. No ARM-style vector table: reset is the dsPIC33A reset
 *        vector at 0x800000 to the XC-DSC crt0; the app is entered by jumping to its
 *        own reset entry.
 *
 * dsPIC33A vs dsPIC33CH: single-core (no master/slave split), flat 24-bit linear
 * program space (reset @ 0x800000, IVT @ 0x800004, user program @ 0x801000), 32-bit
 * SFRs, new UART block. Covers the pin-compatible TQFP/QFN-64-4 family
 * (256/512 KB × MC/MPS × 206/506). HARDWARE-PLAUSIBLE, NOT silicon-verified.
 */
#include "dspic33ak_regs.h"
#include "hal.h"
#include "config.h"
#include "driver_nvm_dspic33ak.h"
#include "driver_gpio_dspic33ak.h"

static const hal_memmap_t k_mm = {
    .flash_base = 0u,                     /* host byte view starts at 0 */
    .flash_size = DSP_FLASH_INSTR_WORDS * DSP_FLASH_BYTES_PER_WORD,
    .app_base   = BL_APP_BASE,
    .page_size  = DSP_FLASH_ROW_BYTES,    /* write granularity = row  */
    .erase_size = DSP_FLASH_PAGE_BYTES,   /* erase granularity = page */
    .bl_size    = BL_REGION_SIZE,
};

const hal_memmap_t *hal_memmap(void) { return &k_mm; }

void hal_clock_init(void)
{
    /* TODO HW: configure the FRC/PLL clock tree (OSCCTRL/PLL) for BL_UART_FCY. */
    nvm_dspic_init();
    dspic_led_init();
}

bl_status_t hal_flash_erase(bl_addr_t a, uint32_t n) { return nvm_dspic_erase(a, n); }
bl_status_t hal_flash_write(bl_addr_t a, const uint8_t *d, uint32_t n) { return nvm_dspic_write(a, d, n); }
bl_status_t hal_flash_read (bl_addr_t a, uint8_t *d, uint32_t n) { return nvm_dspic_read(a, d, n); }

void hal_led(bool on) { dspic_led(on); }

void hal_reset(void)
{
    /* TODO HW: software reset via __asm__("reset") (XC-DSC) or a forced RCON event. */
    for (;;) { }
}

bool hal_entry_trigger(void)
{
    /*
     * Stay in the bootloader when no app is present. The application's first
     * instruction word at BL_APP_BASE is erased flash = 0xFFFF (phantom 0). We read
     * the 4-byte word view; all-ones low word ⇒ no app.
     */
    uint8_t w[4];
    nvm_dspic_read(k_mm.app_base, w, 4);
    return (w[0] == 0xFFu && w[1] == 0xFFu);
}

void hal_jump_to_app(bl_addr_t app_base)
{
    /*
     * dsPIC33A has no VTOR/vector relocation. The application is built so its reset
     * entry lives at BL_APP_BASE; we transfer control by calling that program
     * address. Under XC-DSC a proper port uses a computed-goto trampoline; the C
     * call below models the hand-off and never returns on success.
     */
    ((void (*)(void))(uintptr_t)app_base)();
    for (;;) { }
}

/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file hal_dspic33ch.c
 * \brief dsPIC33CH512MP508 (16-bit DSC, master core) driver-layer API. NVMCON flash,
 *        PORT LED, UART1. No ARM-style vector table: reset is a GOTO at PC=0 to the
 *        startup; the app is entered by jumping to its reset GOTO. UNVERIFIED — no
 *        XC16 toolchain here (see src/dspic/README.md).
 *
 * Dual-core note: the dsPIC33CH has a master + a slave core. The bootloader runs on
 * and programs only the MASTER. The slave's program image lives in a separate slave
 * flash panel released by the master at runtime (S1CON/MSI); managing the slave is
 * out of scope here and documented as a TODO. We never start the slave.
 */
#include "dspic33ch_regs.h"
#include "hal.h"
#include "config.h"
#include "driver_nvm_dspic33ch.h"
#include "driver_gpio_dspic33ch.h"

static const hal_memmap_t k_mm = {
    .flash_base = DSP_FLASH_BASE,
    .flash_size = DSP_FLASH_INSTR_WORDS * DSP_FLASH_BYTES_PER_WORD,
    .app_base   = BL_APP_BASE,
    .page_size  = DSP_FLASH_ROW_BYTES,    /* write granularity = row */
    .erase_size = DSP_FLASH_PAGE_BYTES,   /* erase granularity = page */
    .bl_size    = BL_REGION_SIZE,
};

const hal_memmap_t *hal_memmap(void) { return &k_mm; }

void hal_clock_init(void)
{
    /* TODO: configure the FRC/PLL clock tree (OSCCON/CLKDIV) for BL_UART_FCY. */
    nvm_dspic_init();
    dspic_led_init();
}

bl_status_t hal_flash_erase(bl_addr_t a, uint32_t n) { return nvm_dspic_erase(a, n); }
bl_status_t hal_flash_write(bl_addr_t a, const uint8_t *d, uint32_t n) { return nvm_dspic_write(a, d, n); }
bl_status_t hal_flash_read (bl_addr_t a, uint8_t *d, uint32_t n) { return nvm_dspic_read(a, d, n); }

void hal_led(bool on) { dspic_led(on); }

void hal_reset(void)
{
    /* TODO: software reset via __asm__("reset") (XC16) or a forced RCON/WDT event. */
    for (;;) { }
}

bool hal_entry_trigger(void)
{
    /*
     * Stay in the bootloader when no app is present. On dsPIC the application's
     * first instruction word at BL_APP_BASE is erased flash = 0xFFFF (phantom 0).
     * We read the 4-byte word view; all-ones low word ⇒ no app.
     */
    uint8_t w[4];
    nvm_dspic_read(k_mm.app_base, w, 4);
    return (w[0] == 0xFFu && w[1] == 0xFFu);
}

void hal_jump_to_app(bl_addr_t app_base)
{
    /*
     * dsPIC has no VTOR/vector relocation. The application is built so its reset
     * GOTO lives at BL_APP_BASE; we transfer control by calling that program
     * address as a function (a GOTO to the app's entry). Under XC16 a proper port
     * uses an inline `goto __APP_RESET` or a computed-goto trampoline; the C call
     * below models the hand-off and never returns on success.
     */
    ((void (*)(void))(uintptr_t)app_base)();
    for (;;) { }
}

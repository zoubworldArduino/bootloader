/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file hal_dspic33ck.c
 * \brief dsPIC33CK (16-bit DSC, single-core dsPIC33C) driver-layer API. Flat-NVMADR
 *        flash (NVMSRCADR row source, like 33CH), PORT LED, the NEW high-baud UART1.
 *        No ARM-style vector table: reset is a GOTO at PC=0 to the startup; the app is
 *        entered by jumping to its reset GOTO. Single-core — no master/slave panels.
 */
#include "dspic33ck_regs.h"
#include "hal.h"
#include "config.h"
#include "driver_nvm_dspic33ck.h"
#include "driver_gpio_dspic33ck.h"

static const hal_memmap_t k_mm = {
    .flash_base = DSP_FLASH_BASE,
    .flash_size = DSP_FLASH_INSTR_WORDS * DSP_FLASH_BYTES_PER_WORD,
    .app_base   = BL_APP_BASE,
    .page_size  = DSP_FLASH_ROW_BYTES,
    .erase_size = DSP_FLASH_PAGE_BYTES,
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
    uint8_t w[4];
    nvm_dspic_read(k_mm.app_base, w, 4);
    return (w[0] == 0xFFu && w[1] == 0xFFu);
}

void hal_jump_to_app(bl_addr_t app_base)
{
    ((void (*)(void))(uintptr_t)app_base)();
    for (;;) { }
}

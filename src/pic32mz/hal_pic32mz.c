/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file hal_pic32mz.c
 * \brief PIC32MZ2048EFH100 (MIPS32 microAptiv / M-class) driver-layer API. NVMCON
 *        program flash (2 MB, ROW 2 KB / PAGE 16 KB), a PORTD LED and UART1. The MIPS
 *        reset is a vector at boot flash 0xBFC00000 provided by the XC32 crt0; the app
 *        is entered by jumping to its KSEG0 entry address.
 *
 * Clock: hal_clock_init() keeps the reset default (FRC 8 MHz, SYSCLK = FRC, PBCLK2
 * feeds the UART). At 8 MHz the prefetch unit (PRECON) needs 0 flash wait states, so
 * we leave PRECON at its reset value. A production port would bring up the 200 MHz
 * SPLL via OSCCON/SPLLCON, raise PRECON.PFMWS accordingly, and re-tune the UART
 * divisor; documented in config.h.
 */
#include "pic32mz_regs.h"
#include "hal.h"
#include "config.h"
#include "driver_nvm_pic32mz.h"
#include "driver_gpio_pic32mz.h"

static const hal_memmap_t k_mm = {
    .flash_base = PIC32_FLASH_BASE_KVA,
    .flash_size = PIC32_FLASH_SIZE,
    .app_base   = BL_APP_BASE,
    .page_size  = PIC32_FLASH_ROW_BYTES,    /* write granularity = row  */
    .erase_size = PIC32_FLASH_PAGE_BYTES,   /* erase granularity = page */
    .bl_size    = BL_REGION_SIZE,
};

const hal_memmap_t *hal_memmap(void) { return &k_mm; }

void hal_clock_init(void)
{
    /* Reset default: FRC 8 MHz, PBCLK2 = SYSCLK, PRECON 0 wait states.
     * TODO: enable the 200 MHz SPLL and raise PRECON.PFMWS. */
    nvm_pic32_init();
    pic32_led_init();
}

bl_status_t hal_flash_erase(bl_addr_t a, uint32_t n) { return nvm_pic32_erase(a, n); }
bl_status_t hal_flash_write(bl_addr_t a, const uint8_t *d, uint32_t n) { return nvm_pic32_write(a, d, n); }
bl_status_t hal_flash_read (bl_addr_t a, uint8_t *d, uint32_t n) { return nvm_pic32_read(a, d, n); }

void hal_led(bool on) { pic32_led(on); }

void hal_reset(void)
{
    /*
     * Software reset via the RSWRST system register: unlock (SYSKEY 0xAA996655,
     * 0x556699AA), set RSWRST.SWRST, then read RSWRST to trigger. We model the
     * trigger and spin; XC32 also exposes the system-service reset.
     */
    SYSKEY = 0u;
    SYSKEY = 0xAA996655u;
    SYSKEY = 0x556699AAu;
    RSWRSTSET = 1u;
    (void)RSWRST;            /* the read arms the reset */
    for (;;) { }
}

bool hal_entry_trigger(void)
{
    /*
     * Stay in the bootloader when no app is present. Erased program flash reads
     * 0xFFFFFFFF; an absent app shows all-ones at the application's KSEG0 base.
     */
    uint8_t w[4];
    nvm_pic32_read(k_mm.app_base, w, 4);
    return (w[0] == 0xFFu && w[1] == 0xFFu && w[2] == 0xFFu && w[3] == 0xFFu);
}

void hal_jump_to_app(bl_addr_t app_base)
{
    /*
     * PIC32/MIPS has no VTOR/vector relocation: the application is built so its
     * entry (crt0 / reset trampoline) lives at app_base in KSEG0. We transfer
     * control by calling that address as a function; never returns on success.
     */
    ((void (*)(void))(uintptr_t)app_base)();
    for (;;) { }
}

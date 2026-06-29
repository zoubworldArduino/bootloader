/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file hal_pic18.c
 * \brief PIC18F46K50 implementation of the driver-layer common API (hal.h).
 *
 * Different ISA again: 8-bit PIC18, Harvard, NO memory-mapped program flash (reached
 * only via the table engine), reset vector fixed at 0x0000, interrupt vectors at
 * 0x0008/0x0018. The bootloader sits at the bottom of flash; the application is
 * relocated above the reserved bootloader region (BL_APP_BASE). "Jump to app" =
 * an indirect call to the application's reset entry. UNVERIFIED — XC8 is absent
 * (see src/pic18/README.md).
 */
#include "pic18_regs.h"
#include "hal.h"
#include "config.h"
#include "driver_flash_pic18.h"
#include "driver_gpio_pic18.h"

static const hal_memmap_t k_mm = {
    .flash_base = PIC18_FLASH_BASE,
    .flash_size = PIC18_FLASH_SIZE,
    .app_base   = BL_APP_BASE,
    .page_size  = PIC18_WRITE_BLOCK,
    .erase_size = PIC18_ERASE_ROW,
    .bl_size    = BL_REGION_SIZE,
};

const hal_memmap_t *hal_memmap(void) { return &k_mm; }

void hal_clock_init(void)
{
    /* Classic K50 clock comes from CONFIG words (HFINTOSC/PLL) — no runtime setup.
     * The modern families (K40/K42/Q10/Q43) default to a slow HFINTOSC at reset, so
     * select the 64-MHz HFINTOSC here to match BL_UART_FOSC (OSCCON1 -> HFINTOSC/1).
     * UNVERIFIED (datasheet OSCFRQ code; no board here). */
#if defined(PIC18_MODERN)
    OSCFRQ  = PIC18_OSCFRQ_64MHZ;     /* HFINTOSC = 64 MHz */
    OSCCON1 = 0x60u;                  /* NOSC=110 (HFINTOSC), NDIV=0 (/1) */
#endif
    pic18_flash_init();
    pic18_led_init();
}

bl_status_t hal_flash_erase(bl_addr_t a, uint32_t n) { return pic18_flash_erase(a, n); }
bl_status_t hal_flash_write(bl_addr_t a, const uint8_t *d, uint32_t n) { return pic18_flash_write(a, d, n); }
bl_status_t hal_flash_read (bl_addr_t a, uint8_t *d, uint32_t n) { return pic18_flash_read(a, d, n); }

void hal_led(bool on) { pic18_led(on); }

void hal_reset(void)
{
    /* No software-reset SFR on classic PIC18; RESET is normally a single
     * instruction (XC8 __asm("RESET")). Fall back to a trap if unavailable. */
#ifdef __XC8
    __asm("RESET");
#endif
    for (;;) { }
}

bool hal_entry_trigger(void)
{
    /* Stay in the bootloader when the application slot is blank (erased flash
     * reads 0xFF). Read the first program byte of the app region via the
     * table engine. */
    uint8_t first = 0xFFu;
    (void)pic18_flash_read(k_mm.app_base, &first, 1u);
    return first == 0xFFu;
}

void hal_jump_to_app(bl_addr_t app_base)
{
    /* PIC18 has no vector relocation. The app is built with its reset/interrupt
     * vectors shifted to BL_APP_BASE; hand control over to that reset entry.
     * XC8 cannot call through a computed address (cgpic18 fatal error 1095), so we
     * emit a direct GOTO to the (compile-time-constant) app base. */
#if defined(BL_XC8)
    (void)app_base;                 /* app base is the compile-time BL_APP_BASE */
    asm("goto 0x0800");             /* direct jump to the app reset entry @0x800 */
#else
    ((void (*)(void))(uintptr_t)app_base)();
#endif
    for (;;) { }
}

/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file hal_pic16.c
 * \brief PIC16F1xxxx implementation of the driver-layer common API (hal.h).
 *
 * 8-bit PIC16F1 enhanced mid-range, Harvard, NO memory-mapped program flash (reached
 * only via the NVM controller), reset vector fixed at 0x0000. The bootloader sits at
 * the bottom of flash; the application is relocated above the reserved bootloader
 * region (BL_APP_BASE). "Jump to app" = a direct GOTO to the application's reset
 * entry (the PIC16 core has no vector relocation and XC8 cannot call a computed
 * program address).
 *
 * Addresses in the common HAL are BYTE addresses (Intel-hex convention, 2 bytes per
 * 14-bit program word); the flash driver converts to word addresses for NVMADR.
 */
#include "pic16f1_regs.h"
#include "hal.h"
#include "config.h"
#include "driver_flash_pic16.h"
#include "driver_gpio_pic16.h"

static const hal_memmap_t k_mm = {
    .flash_base = PIC16_FLASH_BASE,
    .flash_size = BL_FLASH_SIZE,
    .app_base   = BL_APP_BASE,
    .page_size  = PIC16_WRITE_BLOCK,
    .erase_size = PIC16_ERASE_ROW,
    .bl_size    = BL_REGION_SIZE,
};

const hal_memmap_t *hal_memmap(void) { return &k_mm; }

void hal_clock_init(void)
{
    /* Fosc comes from the CONFIG words (RSTOSC/HFINTOSC); no runtime clock-tree
     * setup is needed for a fixed-Fosc bootloader. Bring the drivers up. */
    pic16_flash_init();
    pic16_led_init();
}

bl_status_t hal_flash_erase(bl_addr_t a, uint32_t n) { return pic16_flash_erase(a, n); }
bl_status_t hal_flash_write(bl_addr_t a, const uint8_t *d, uint32_t n) { return pic16_flash_write(a, d, n); }
bl_status_t hal_flash_read (bl_addr_t a, uint8_t *d, uint32_t n) { return pic16_flash_read(a, d, n); }

void hal_led(bool on) { pic16_led(on); }

void hal_reset(void)
{
    /* No software-reset SFR; RESET is a single instruction under XC8. */
#ifdef __XC8
    asm("reset");
#endif
    for (;;) { }
}

bool hal_entry_trigger(void)
{
    /* Stay in the bootloader when the application slot is blank (erased flash
     * reads 0x3FFF per word -> 0xFF low byte). Read the first program byte of the
     * app region via the NVM controller. */
    uint8_t first = 0xFFu;
    (void)pic16_flash_read(k_mm.app_base, &first, 1u);
    return first == 0xFFu;
}

void hal_jump_to_app(bl_addr_t app_base)
{
    /* PIC16 has no vector relocation. The app is built relocated to BL_APP_BASE; hand
     * control to that reset entry. XC8 cannot call through a computed address, so we
     * emit a direct GOTO to the compile-time-constant app reset word address. */
#if defined(BL_XC8)
    (void)app_base;                         /* app base is the compile-time constant */
    asm("pagesel " BL_APP_ENTRY_ASM);
    asm("goto "    BL_APP_ENTRY_ASM);
#else
    ((void (*)(void))(uintptr_t)app_base)();
#endif
    for (;;) { }
}

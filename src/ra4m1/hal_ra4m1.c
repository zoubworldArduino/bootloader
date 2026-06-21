/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file hal_ra4m1.c
 * \brief Renesas RA4M1 (R7FA4M1AB) driver-layer API — the Arduino UNO R4 MCU.
 *        New ARM vendor (Renesas, 9th). Cortex-M4F running on the 8 MHz MOCO reset
 *        clock (no PLL setup needed for a polled UART bootloader); FACI/FCU code
 *        flash controller; on-board LED on P102 (Arduino D13); VTOR jump-to-app.
 */
#include "mcu.h"
#include "hal.h"
#include "config.h"
#include "driver_flash_ra4m1.h"

static const hal_memmap_t k_mm = {
    .flash_base = 0x00000000u,
    .flash_size = 256u * 1024u,             /* 256 KB code flash              */
    .app_base   = BL_APP_BASE,
    .page_size  = RA4M1_FLASH_LINE_SIZE,    /* FACI program granularity = 8 B */
    .erase_size = RA4M1_FLASH_BLOCK_SIZE,   /* FACI block erase = 2 KB        */
    .bl_size    = BL_REGION_SIZE,
};

const hal_memmap_t *hal_memmap(void) { return &k_mm; }

void hal_clock_init(void)
{
    /* MOCO 8 MHz is the reset clock; the polled UART runs off PCLKB directly.
     * Configure the on-board LED pin (P102) as a GPIO output, LED off. The PFS
     * registers are write-protected: clear B0WI then set PFSWE to allow writes. */
    PFS_PWPR &= (uint8_t)~PFS_PWPR_B0WI;
    PFS_PWPR |= PFS_PWPR_PFSWE;

    PFS_PmnPFS(RA4M1_LED_PORT, RA4M1_LED_PIN) = PFS_PDR;   /* output, data=0 */

    PFS_PWPR &= (uint8_t)~PFS_PWPR_PFSWE;                  /* re-protect PFS  */

    ra4m1_flash_init();
}

bl_status_t hal_flash_erase(bl_addr_t a, uint32_t n) { return ra4m1_flash_erase(a, n); }
bl_status_t hal_flash_write(bl_addr_t a, const uint8_t *d, uint32_t n) { return ra4m1_flash_write(a, d, n); }
bl_status_t hal_flash_read (bl_addr_t a, uint8_t *d, uint32_t n) { return ra4m1_flash_read(a, d, n); }

/* RA4M1 PORT output via the PmnPFS PODR bit: set to light the active-high LED. */
void hal_led(bool on)
{
    if (on) PFS_PmnPFS(RA4M1_LED_PORT, RA4M1_LED_PIN) |=  PFS_PODR;
    else    PFS_PmnPFS(RA4M1_LED_PORT, RA4M1_LED_PIN) &= ~PFS_PODR;
}

void hal_reset(void) { NVIC_SystemReset(); }

bool hal_entry_trigger(void)
{
    return *(volatile uint32_t *)(k_mm.app_base + 4u) == 0xFFFFFFFFu;
}

void hal_jump_to_app(bl_addr_t app_base)
{
    uint32_t msp = *(volatile uint32_t *)(app_base);
    uint32_t rst = *(volatile uint32_t *)(app_base + 4u);
    __disable_irq();
    SCB->VTOR = app_base;
    __set_MSP(msp);
    __DSB(); __ISB();
    ((void (*)(void))rst)();
    while (1) {}
}

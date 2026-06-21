/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file hal_mk64f.c
 * \brief NXP/Freescale Kinetis MK64FN1M0 driver-layer API (Cortex-M4F). 3rd ARM
 *        vendor (after Atmel/Microchip and ST). FTFE program-flash (4 KB sector /
 *        8 B phrase). Clock stays in the MCG FEI reset mode (~20.97 MHz). Status LED
 *        on PTB22 (FRDM-K64F red), driven via the classic Kinetis PORT/GPIO blocks.
 */
#include "mcu.h"
#include "hal.h"
#include "config.h"
#include "driver_flash_ftfe.h"

#ifndef BL_FLASH_SIZE
#define BL_FLASH_SIZE   (1024u * 1024u)   /* MK64FN1M0 default; MK66FN2M0 overrides */
#endif

static const hal_memmap_t k_memmap = {
    .flash_base = 0x00000000u,
    .flash_size = BL_FLASH_SIZE,
    .app_base   = BL_APP_BASE,
    .page_size  = FTFE_PHRASE_SIZE,
    .erase_size = FTFE_SECTOR_SIZE,
    .bl_size    = BL_REGION_SIZE,
};

const hal_memmap_t *hal_memmap(void) { return &k_memmap; }

static void led_init(void)
{
    SIM->SCGC5 |= SIM_SCGC5_PORTB_MASK;
    PORTB->PCR[BL_LED_PIN] = PORT_PCR_MUX(1);       /* GPIO */
    GPIOB->PDDR |= (1u << BL_LED_PIN);              /* output */
    GPIOB->PSOR  = (1u << BL_LED_PIN);              /* off (active-low LED) */
}

void hal_clock_init(void)
{
    /* MCG remains in its FEI reset mode (~20.97 MHz); no PLL bring-up needed. */
    ftfe_init();
    led_init();
}

bl_status_t hal_flash_erase(bl_addr_t a, uint32_t n) { return ftfe_erase_sector(a, n); }
bl_status_t hal_flash_write(bl_addr_t a, const uint8_t *d, uint32_t n) { return ftfe_program(a, d, n); }
bl_status_t hal_flash_read (bl_addr_t a, uint8_t *d, uint32_t n) { return ftfe_read(a, d, n); }

void hal_led(bool on)
{
    if (on) GPIOB->PCOR = (1u << BL_LED_PIN);       /* active-low: clear = on */
    else    GPIOB->PSOR = (1u << BL_LED_PIN);
}
void hal_reset(void) { NVIC_SystemReset(); }

bool hal_entry_trigger(void)
{
    uint32_t app_reset = *(volatile uint32_t *)(k_memmap.app_base + 4u);
    return app_reset == 0xFFFFFFFFu;
}

void hal_jump_to_app(bl_addr_t app_base)
{
    uint32_t msp = *(volatile uint32_t *)(app_base);
    uint32_t rst = *(volatile uint32_t *)(app_base + 4u);
    __disable_irq();
    SCB->VTOR = app_base & SCB_VTOR_TBLOFF_Msk;
    __set_MSP(msp);
    __DSB(); __ISB();
    ((void (*)(void))rst)();
    while (1) {}
}

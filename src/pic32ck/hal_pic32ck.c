/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file hal_pic32ck.c
 * \brief PIC32CK driver-layer API (layer A). Wires the FLAT PIC32CK NVMCTRL/PORT/
 *        clock drivers behind the MCU-independent hal_* contract. Cortex-M33
 *        (ARMv8-M mainline): VTOR-based app jump, NVIC_SystemReset, U2409-style
 *        block-erase NVMCTRL flash.
 *
 * TrustZone is ignored: the device boots Secure and the bootloader runs Secure with
 * full access; no SAU/IDAU is programmed and no NS callable veneer is emitted.
 */
#include "mcu.h"
#include "hal.h"
#include "config.h"
#include "driver_clock_pic32ck.h"
#include "driver_nvmctrl_pic32ck.h"
#include "driver_port_pic32ck.h"

static const hal_memmap_t k_memmap = {
    .flash_base = PIC32CK_FLASH_BASE,
    .flash_size = PIC32CK_FLASH_SIZE,
    .app_base   = BL_APP_BASE,
    .page_size  = NVMCTRL_PIC32CK_PAGE_SIZE,
    .erase_size = NVMCTRL_PIC32CK_BLOCK_SIZE,
    .bl_size    = BL_REGION_SIZE,
};

const hal_memmap_t *hal_memmap(void) { return &k_memmap; }

void hal_clock_init(void)
{
    clock_pic32ck_init();
    nvmctrl_pic32ck_init();
    port_pic32ck_set_dir(BL_LED_PIN, PORT_OUT);
}

bl_status_t hal_flash_erase(bl_addr_t a, uint32_t n) { return nvmctrl_pic32ck_erase_block(a, n); }
bl_status_t hal_flash_write(bl_addr_t a, const uint8_t *d, uint32_t n) { return nvmctrl_pic32ck_write_page(a, d, n); }
bl_status_t hal_flash_read (bl_addr_t a, uint8_t *d, uint32_t n) { return nvmctrl_pic32ck_read(a, d, n); }

void hal_led(bool on) { port_pic32ck_write(BL_LED_PIN, on); }
void hal_reset(void)  { NVIC_SystemReset(); }

bool hal_entry_trigger(void)
{
    /* Stay in the bootloader when no valid app is programmed (blank reset vector). */
    uint32_t app_reset = *(volatile uint32_t *)(k_memmap.app_base + 4u);
    return app_reset == 0xFFFFFFFFu;
}

void hal_jump_to_app(bl_addr_t app_base)
{
    uint32_t msp = *(volatile uint32_t *)(app_base);
    uint32_t rst = *(volatile uint32_t *)(app_base + 4u);
    __disable_irq();
    SCB->VTOR = app_base & SCB_VTOR_TBLOFF_Msk;   /* ARMv8-M mainline has VTOR */
    __set_MSP(msp);
    __DSB(); __ISB();
    ((void (*)(void))rst)();
    while (1) {}
}

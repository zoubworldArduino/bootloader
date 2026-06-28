/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file hal_pic32cm.c
 * \brief PIC32CM driver-layer API (layer A). Wires the FLAT PIC32CM NVMCTRL/PORT/
 *        clock drivers behind the MCU-independent hal_* contract. Shared by both
 *        PIC32CM cores (M0+ MC, M23 LS): VTOR-based app jump, NVIC_SystemReset,
 *        U2207/U2802-style row-erase NVMCTRL flash.
 *
 * TrustZone (PIC32CM LS only) is ignored: the device boots Secure and the
 * bootloader runs Secure with full access; no SAU/IDAU is programmed and no NS
 * callable veneer is emitted.
 */
#include "mcu.h"
#include "hal.h"
#include "config.h"
#include "driver_clock_pic32cm.h"
#include "driver_nvmctrl_pic32cm.h"
#include "driver_port_pic32cm.h"

static const hal_memmap_t k_memmap = {
    .flash_base = PIC32CM_FLASH_BASE,
    .flash_size = PIC32CM_FLASH_SIZE,
    .app_base   = BL_APP_BASE,
    .page_size  = NVMCTRL_PIC32CM_PAGE_SIZE,
    .erase_size = NVMCTRL_PIC32CM_ROW_SIZE,
    .bl_size    = BL_REGION_SIZE,
};

const hal_memmap_t *hal_memmap(void) { return &k_memmap; }

void hal_clock_init(void)
{
    clock_pic32cm_init();
    nvmctrl_pic32cm_init();
    port_pic32cm_set_dir(BL_LED_PIN, PORT_OUT);
}

bl_status_t hal_flash_erase(bl_addr_t a, uint32_t n) { return nvmctrl_pic32cm_erase_row(a, n); }
bl_status_t hal_flash_write(bl_addr_t a, const uint8_t *d, uint32_t n) { return nvmctrl_pic32cm_write_page(a, d, n); }
bl_status_t hal_flash_read (bl_addr_t a, uint8_t *d, uint32_t n) { return nvmctrl_pic32cm_read(a, d, n); }

void hal_led(bool on) { port_pic32cm_write(BL_LED_PIN, on); }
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
    SCB->VTOR = app_base & SCB_VTOR_TBLOFF_Msk;   /* SAM M0+/M23 implement VTOR */
    __set_MSP(msp);
    __DSB(); __ISB();
    ((void (*)(void))rst)();
    while (1) {}
}

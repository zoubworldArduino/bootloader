/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_flash_nvmctrl_mega0.c
 * \brief megaAVR-0 (ATmega809/1609/3209/4809) NVMCTRL program/erase.
 *
 * Same memory-mapped page-buffer model as the AVR Dx driver, but the megaAVR-0
 * NVMCTRL uses different command codes (PAGEERASE / PAGEWRITE, not FLPER / FLWR) and a
 * single FBUSY status bit. The page buffer is filled by ordinary stores into the
 * mapped flash window; a CCP-protected command then commits it. Page = 128 B
 * (PROGMEM_PAGE_SIZE). Flash is 8/16/32/48 KB, fully covered by the 0x4000 window.
 */
#include "mcu.h"
#include "driver_flash_avrxmega3.h"

#define MAPPED(addr)   ((volatile uint8_t *)(MAPPED_PROGMEM_START + (uint16_t)(addr)))

/* CCP-protected store to NVMCTRL.CTRLA (command). The key write opens a short window
 * during which the next store must land — keep the two stores adjacent. */
static inline void nvm_cmd(uint8_t cmd)
{
    while (NVMCTRL.STATUS & (NVMCTRL_FBUSY_bm | NVMCTRL_EEBUSY_bm)) { }
    CCP = CCP_SPM_gc;
    NVMCTRL.CTRLA = cmd;
    while (NVMCTRL.STATUS & (NVMCTRL_FBUSY_bm | NVMCTRL_EEBUSY_bm)) { }
}

void avrxmega3_flash_init(void)
{
    while (NVMCTRL.STATUS & (NVMCTRL_FBUSY_bm | NVMCTRL_EEBUSY_bm)) { }
}

bl_status_t avrxmega3_flash_erase(uint32_t addr, uint32_t len)
{
    uint32_t a = addr & ~(uint32_t)(PROGMEM_PAGE_SIZE - 1u);
    uint32_t end = addr + len;
    for (; a < end; a += PROGMEM_PAGE_SIZE) {
        *MAPPED(a) = 0xFFu;                     /* point the page address */
        nvm_cmd(NVMCTRL_CMD_PAGEERASE_gc);      /* erase one flash page */
    }
    return BL_OK;
}

bl_status_t avrxmega3_flash_write(uint32_t addr, const uint8_t *data, uint32_t len)
{
    while (len) {
        uint16_t page_off = (uint16_t)(addr & (PROGMEM_PAGE_SIZE - 1u));
        uint16_t room = (uint16_t)(PROGMEM_PAGE_SIZE - page_off);
        uint16_t chunk = (len < room) ? (uint16_t)len : room;

        for (uint16_t i = 0; i < chunk; i++)
            *MAPPED(addr + i) = data[i];        /* fill the flash page buffer */
        nvm_cmd(NVMCTRL_CMD_PAGEWRITE_gc);      /* write the page buffer to flash */

        addr += chunk; data += chunk; len -= chunk;
    }
    return BL_OK;
}

bl_status_t avrxmega3_flash_read(uint32_t addr, uint8_t *data, uint32_t len)
{
    for (uint32_t i = 0; i < len; i++) data[i] = *MAPPED(addr + i);
    return BL_OK;
}

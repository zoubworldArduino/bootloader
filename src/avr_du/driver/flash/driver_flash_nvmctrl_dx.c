/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_flash_nvmctrl_dx.c
 * \brief AVR Dx NVMCTRL program/erase. CCP-protected command writes; page buffer
 *        filled via stores into the mapped flash window at MAPPED_PROGMEM_START.
 */
#include "mcu.h"
#include "driver_flash_nvmctrl_dx.h"

#define MAPPED(addr)   ((volatile uint8_t *)(MAPPED_PROGMEM_START + (uint16_t)(addr)))

/* CCP-protected store to NVMCTRL.CTRLA (command). The key write opens a short window
 * during which the next store must land — keep the two stores adjacent. */
static inline void nvm_cmd(uint8_t cmd)
{
    CCP = CCP_SPM_gc;
    NVMCTRL.CTRLA = cmd;
    while (NVMCTRL.STATUS & (NVMCTRL_EEBUSY_bm | NVMCTRL_FLBUSY_bm)) { }
}

void avrdx_flash_init(void)
{
    while (NVMCTRL.STATUS & (NVMCTRL_EEBUSY_bm | NVMCTRL_FLBUSY_bm)) { }
}

bl_status_t avrdx_flash_erase(uint32_t addr, uint32_t len)
{
    uint32_t a = addr & ~(uint32_t)(PROGMEM_PAGE_SIZE - 1u);
    uint32_t end = addr + len;
    for (; a < end; a += PROGMEM_PAGE_SIZE) {
        *MAPPED(a) = 0xFFu;                 /* point the page address */
        nvm_cmd(NVMCTRL_CMD_FLPER_gc);      /* flash page erase */
    }
    return BL_OK;
}

bl_status_t avrdx_flash_write(uint32_t addr, const uint8_t *data, uint32_t len)
{
    while (len) {
        uint16_t page_off = (uint16_t)(addr & (PROGMEM_PAGE_SIZE - 1u));
        uint16_t room = (uint16_t)(PROGMEM_PAGE_SIZE - page_off);
        uint16_t chunk = (len < room) ? (uint16_t)len : room;

        for (uint16_t i = 0; i < chunk; i++)
            *MAPPED(addr + i) = data[i];    /* fill the flash page buffer */
        nvm_cmd(NVMCTRL_CMD_FLWR_gc);       /* write the page buffer to flash */

        addr += chunk; data += chunk; len -= chunk;
    }
    return BL_OK;
}

bl_status_t avrdx_flash_read(uint32_t addr, uint8_t *data, uint32_t len)
{
    for (uint32_t i = 0; i < len; i++) data[i] = *MAPPED(addr + i);
    return BL_OK;
}

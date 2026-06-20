/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_flashc_uc3.c
 * \brief AT32UC3 FLASHC (AVR32): fill the page latch via mapped writes, then issue
 *        Write-Page (FCMD). Flash is memory-mapped for reads. UNVERIFIED (see README).
 */
#include "uc3_regs.h"
#include "driver_flashc_uc3.h"

static void fcmd(uint32_t page, uint32_t cmd)
{
    UC3_FLASH_FCMD = UC3_FLASH_FKEY | UC3_FLASH_PAGEN(page) | (cmd & 0x3Fu);
    while (!(UC3_FLASH_FSR & UC3_FLASH_FSR_FRDY)) { }
}

void flashc_uc3_init(void) { }

bl_status_t flashc_uc3_erase(uint32_t addr, uint32_t len)
{
    uint32_t a = addr & ~((uint32_t)UC3_FLASH_PAGE_SIZE - 1u);
    for (; a < addr + len; a += UC3_FLASH_PAGE_SIZE)
        fcmd((a - UC3_IFLASH_ADDR) / UC3_FLASH_PAGE_SIZE, UC3_FLASH_CMD_EP);
    return BL_OK;
}

bl_status_t flashc_uc3_write(uint32_t addr, const uint8_t *data, uint32_t len)
{
    if ((addr & 3u) || (len & 3u)) return BL_ERR_PARAM;
    while (len) {
        uint32_t chunk = (len < UC3_FLASH_PAGE_SIZE) ? len : UC3_FLASH_PAGE_SIZE;
        volatile uint32_t *dst = (volatile uint32_t *)(uintptr_t)addr;
        const uint8_t *s = data;
        for (uint32_t i = 0; i < chunk; i += 4) {
            *dst++ = (uint32_t)s[0] | ((uint32_t)s[1] << 8)
                   | ((uint32_t)s[2] << 16) | ((uint32_t)s[3] << 24);
            s += 4;
        }
        fcmd((addr - UC3_IFLASH_ADDR) / UC3_FLASH_PAGE_SIZE, UC3_FLASH_CMD_WP);
        addr += chunk; data += chunk; len -= chunk;
    }
    return BL_OK;
}

bl_status_t flashc_uc3_read(uint32_t addr, uint8_t *data, uint32_t len)
{
    const uint8_t *src = (const uint8_t *)(uintptr_t)addr;   /* flash memory-mapped */
    for (uint32_t i = 0; i < len; i++) data[i] = src[i];
    return BL_OK;
}

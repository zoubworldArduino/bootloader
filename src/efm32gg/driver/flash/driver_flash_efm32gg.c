/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_flash_efm32gg.c
 * \brief EFM32GG MSC (Memory System Controller) self-programming: unlock the MSC,
 *        enable writes (WRITECTRL.WREN), erase 4 KB pages (WRITECMD.ERASEPAGE) and
 *        program 32-bit words (ADDRB/LADDRIM, WDATA, WRITECMD.WRITEONCE). Reads are
 *        memory-mapped at 0x00000000. Polls STATUS.BUSY / STATUS.WDATAREADY.
 */
#include "mcu.h"
#include "driver_flash_efm32gg.h"

#define EFM32GG_FLASH_SIZE  (1024u * 1024u)

static void msc_unlock(void)
{
    MSC_LOCK = MSC_UNLOCK_CODE;       /* unlock the MSC config registers   */
    MSC_WRITECTRL |= MSC_WRITECTRL_WREN;
}

void efm32gg_flash_init(void) { msc_unlock(); }

bl_status_t efm32gg_flash_erase(uint32_t addr, uint32_t len)
{
    if (len == 0u) return BL_OK;
    if (addr + len > EFM32GG_FLASH_BASE + EFM32GG_FLASH_SIZE) return BL_ERR_RANGE;

    uint32_t first = addr & ~(EFM32GG_PAGE_SIZE - 1u);
    uint32_t last  = (addr + len - 1u) & ~(EFM32GG_PAGE_SIZE - 1u);
    msc_unlock();
    for (uint32_t page = first; page <= last; page += EFM32GG_PAGE_SIZE) {
        while (MSC_STATUS & MSC_STATUS_BUSY) { }
        MSC_ADDRB    = page;
        MSC_WRITECMD = MSC_WRITECMD_LADDRIM;     /* load address */
        if (MSC_STATUS & (MSC_STATUS_INVADDR | MSC_STATUS_LOCKED)) return BL_ERR_RANGE;
        MSC_WRITECMD = MSC_WRITECMD_ERASEPAGE;
        while (MSC_STATUS & MSC_STATUS_BUSY) { }
    }
    return BL_OK;
}

bl_status_t efm32gg_flash_write(uint32_t addr, const uint8_t *data, uint32_t len)
{
    if ((addr & 3u) || (len & 3u)) return BL_ERR_PARAM;
    if (addr + len > EFM32GG_FLASH_BASE + EFM32GG_FLASH_SIZE) return BL_ERR_RANGE;

    msc_unlock();
    /* Load the start address once; the MSC auto-increments after each word. */
    while (MSC_STATUS & MSC_STATUS_BUSY) { }
    MSC_ADDRB    = addr;
    MSC_WRITECMD = MSC_WRITECMD_LADDRIM;
    if (MSC_STATUS & (MSC_STATUS_INVADDR | MSC_STATUS_LOCKED)) return BL_ERR_RANGE;

    for (uint32_t i = 0; i < len; i += 4u) {
        uint32_t w = (uint32_t)data[i] | ((uint32_t)data[i + 1] << 8)
                   | ((uint32_t)data[i + 2] << 16) | ((uint32_t)data[i + 3] << 24);
        while (!(MSC_STATUS & MSC_STATUS_WDATAREADY)) { }
        MSC_WDATA    = w;
        MSC_WRITECMD = MSC_WRITECMD_WRITEONCE;   /* program + auto-increment addr */
        while (MSC_STATUS & MSC_STATUS_BUSY) { }
    }
    MSC_WRITECMD = MSC_WRITECMD_WRITEEND;
    return BL_OK;
}

bl_status_t efm32gg_flash_read(uint32_t addr, uint8_t *data, uint32_t len)
{
    const uint8_t *src = (const uint8_t *)(uintptr_t)addr;
    for (uint32_t i = 0; i < len; i++) data[i] = src[i];
    return BL_OK;
}

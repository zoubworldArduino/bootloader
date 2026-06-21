/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file driver_flash_ch32.c \brief CH32V307 FLASH (WCH FPEC clone): unlock,
 *  4 KB standard page erase, 16-bit half-word program. Reads memory-mapped @0x08000000.
 *  Same unlock/program model as STM32F1; standard mode (not the WCH 256 B fast mode). */
#include "mcu.h"
#include "driver_flash_ch32.h"

static void flash_unlock(void)
{
    if (FLASH_CTLR & FLASH_CTLR_LOCK) {
        FLASH_KEYR = FLASH_KEY1;
        FLASH_KEYR = FLASH_KEY2;
    }
}

void ch32_flash_init(void) { flash_unlock(); }

bl_status_t ch32_flash_erase(uint32_t addr, uint32_t len)
{
    flash_unlock();
    for (uint32_t a = addr & ~(CH32_PAGE_SIZE - 1u); a < addr + len; a += CH32_PAGE_SIZE) {
        while (FLASH_STATR & FLASH_STATR_BSY) { }
        FLASH_CTLR |= FLASH_CTLR_PER;
        FLASH_ADDR  = a;
        FLASH_CTLR |= FLASH_CTLR_STRT;
        while (FLASH_STATR & FLASH_STATR_BSY) { }
        FLASH_CTLR &= ~FLASH_CTLR_PER;
    }
    return BL_OK;
}

bl_status_t ch32_flash_write(uint32_t addr, const uint8_t *data, uint32_t len)
{
    if ((addr & 1u) || (len & 1u)) return BL_ERR_PARAM;
    flash_unlock();
    FLASH_CTLR |= FLASH_CTLR_PG;
    for (uint32_t i = 0; i < len; i += 2) {
        *(volatile uint16_t *)(uintptr_t)(addr + i) =
            (uint16_t)(data[i] | (uint16_t)(data[i + 1] << 8));
        while (FLASH_STATR & FLASH_STATR_BSY) { }
    }
    FLASH_CTLR &= ~FLASH_CTLR_PG;
    return BL_OK;
}

bl_status_t ch32_flash_read(uint32_t addr, uint8_t *data, uint32_t len)
{
    const uint8_t *src = (const uint8_t *)(uintptr_t)addr;
    for (uint32_t i = 0; i < len; i++) data[i] = src[i];
    return BL_OK;
}

/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_flash_tm4c123.c
 * \brief TM4C123GH6PM self-programming via the TI flash controller. The 256 KB
 *        internal flash is memory-mapped at 0x00000000 and read directly. To
 *        program a 32-bit word: load FMA with the (word-aligned) address, FMD with
 *        the data, then write FMC = WRKEY | WRITE and poll until the WRITE bit
 *        self-clears. To erase a 1 KB page: load FMA with the page base, write
 *        FMC = WRKEY | ERASE and poll until the ERASE bit self-clears. WRKEY is the
 *        TI command key 0xA442 (in bits 31:16 of FMC).
 */
#include "mcu.h"
#include "driver_flash_tm4c123.h"

void tm4c123_flash_init(void) { /* No unlock sequence: WRKEY in FMC gates writes. */ }

bl_status_t tm4c123_flash_erase(uint32_t addr, uint32_t len)
{
    if (len == 0u) return BL_OK;
    /* Round down to the page the range starts in, walk page by page. */
    uint32_t first = addr & ~(TM4C123_PAGE_SIZE - 1u);
    uint32_t last  = (addr + len - 1u) & ~(TM4C123_PAGE_SIZE - 1u);

    for (uint32_t p = first; p <= last; p += TM4C123_PAGE_SIZE) {
        FLASH_FMA = p;
        FLASH_FMC = FLASH_WRKEY | FLASH_FMC_ERASE;
        while (FLASH_FMC & FLASH_FMC_ERASE) { }      /* self-clears when done   */
    }
    return BL_OK;
}

bl_status_t tm4c123_flash_write(uint32_t addr, const uint8_t *data, uint32_t len)
{
    if ((addr & 3u) || (len & 3u)) return BL_ERR_PARAM;

    for (uint32_t i = 0; i < len; i += 4) {
        uint32_t w = (uint32_t)data[i] | ((uint32_t)data[i+1] << 8)
                   | ((uint32_t)data[i+2] << 16) | ((uint32_t)data[i+3] << 24);
        FLASH_FMA = addr + i;
        FLASH_FMD = w;
        FLASH_FMC = FLASH_WRKEY | FLASH_FMC_WRITE;
        while (FLASH_FMC & FLASH_FMC_WRITE) { }       /* self-clears when done   */
    }
    return BL_OK;
}

bl_status_t tm4c123_flash_read(uint32_t addr, uint8_t *data, uint32_t len)
{
    const uint8_t *src = (const uint8_t *)(uintptr_t)addr;
    for (uint32_t i = 0; i < len; i++) data[i] = src[i];
    return BL_OK;
}

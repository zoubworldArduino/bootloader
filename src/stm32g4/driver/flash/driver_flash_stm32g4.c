/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file driver_flash_stm32g4.c \brief STM32G431 embedded flash (FPEC, G4 flavour):
 *  unlock, 2 KB page erase (CR.PER + page number in CR.PNB[3:10] + STRT), and
 *  DOUBLE-WORD (64-bit) program (CR.PG, two consecutive 32-bit stores per dword,
 *  then poll SR.BSY/EOP). The G4 FPEC differs from the F1 (1 KB page, FLASH->AR,
 *  half-word program) and the F4 (sectors, PSIZE, word program): here the unit is
 *  a 2 KB page selected by number, and programming MUST be a full double-word.
 *  Reads are memory-mapped @0x08000000. */
#include "mcu.h"
#include "driver_flash_stm32g4.h"

static void flash_unlock(void)
{
    if (FLASH_CR & FLASH_CR_LOCK) {
        FLASH_KEYR = FLASH_KEY1;
        FLASH_KEYR = FLASH_KEY2;
    }
}

static void flash_clear_eop(void) { FLASH_SR = FLASH_SR_EOP; }   /* EOP is write-1-to-clear */

void stm32g4_flash_init(void) { flash_unlock(); }

bl_status_t stm32g4_flash_erase(uint32_t addr, uint32_t len)
{
    if (len == 0u) return BL_OK;
    flash_unlock();
    uint32_t first = (addr - STM32G4_FLASH_BASE) / STM32G4_PAGE_SIZE;
    uint32_t last  = (addr + len - 1u - STM32G4_FLASH_BASE) / STM32G4_PAGE_SIZE;
    for (uint32_t page = first; page <= last; page++) {
        while (FLASH_SR & FLASH_SR_BSY) { }
        flash_clear_eop();
        FLASH_CR &= ~FLASH_CR_PNB_Msk;
        FLASH_CR |= FLASH_CR_PER | ((page << FLASH_CR_PNB_Pos) & FLASH_CR_PNB_Msk);
        FLASH_CR |= FLASH_CR_STRT;
        while (FLASH_SR & FLASH_SR_BSY) { }
        FLASH_CR &= ~FLASH_CR_PER;
    }
    return BL_OK;
}

bl_status_t stm32g4_flash_write(uint32_t addr, const uint8_t *data, uint32_t len)
{
    if ((addr & 7u) || (len & 7u)) return BL_ERR_PARAM;   /* double-word aligned */
    flash_unlock();
    FLASH_CR |= FLASH_CR_PG;
    for (uint32_t i = 0; i < len; i += 8) {
        while (FLASH_SR & FLASH_SR_BSY) { }
        flash_clear_eop();
        /* One 64-bit programming = two consecutive 32-bit stores (low word first). */
        uint32_t lo = (uint32_t)data[i]     | ((uint32_t)data[i + 1] << 8)
                    | ((uint32_t)data[i + 2] << 16) | ((uint32_t)data[i + 3] << 24);
        uint32_t hi = (uint32_t)data[i + 4] | ((uint32_t)data[i + 5] << 8)
                    | ((uint32_t)data[i + 6] << 16) | ((uint32_t)data[i + 7] << 24);
        *(volatile uint32_t *)(uintptr_t)(addr + i)     = lo;
        *(volatile uint32_t *)(uintptr_t)(addr + i + 4) = hi;
        while (FLASH_SR & FLASH_SR_BSY) { }
    }
    FLASH_CR &= ~FLASH_CR_PG;
    return BL_OK;
}

bl_status_t stm32g4_flash_read(uint32_t addr, uint8_t *data, uint32_t len)
{
    const uint8_t *src = (const uint8_t *)(uintptr_t)addr;
    for (uint32_t i = 0; i < len; i++) data[i] = src[i];
    return BL_OK;
}

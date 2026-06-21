/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file driver_flash_stm32f1.c \brief STM32F103 embedded flash (FPEC, F1 flavour):
 *  unlock, 1 KB page erase (FLASH->AR), half-word (16-bit) program. The F1 FPEC
 *  differs from the F4: no sectors/PSIZE, erase address goes in FLASH->AR, and
 *  the program granularity is a half-word. Reads are memory-mapped @0x08000000. */
#include "mcu.h"
#include "driver_flash_stm32f1.h"

static void flash_unlock(void)
{
    if (FLASH_CR & FLASH_CR_LOCK) {
        FLASH_KEYR = FLASH_KEY1;
        FLASH_KEYR = FLASH_KEY2;
    }
}

void stm32f1_flash_init(void) { flash_unlock(); }

bl_status_t stm32f1_flash_erase(uint32_t addr, uint32_t len)
{
    if (len == 0u) return BL_OK;
    flash_unlock();
    for (uint32_t a = addr & ~(STM32F1_PAGE_SIZE - 1u); a < addr + len; a += STM32F1_PAGE_SIZE) {
        while (FLASH_SR & FLASH_SR_BSY) { }
        FLASH_CR |= FLASH_CR_PER;
        FLASH_AR  = a;
        FLASH_CR |= FLASH_CR_STRT;
        while (FLASH_SR & FLASH_SR_BSY) { }
        FLASH_CR &= ~FLASH_CR_PER;
    }
    return BL_OK;
}

bl_status_t stm32f1_flash_write(uint32_t addr, const uint8_t *data, uint32_t len)
{
    if ((addr & 1u) || (len & 1u)) return BL_ERR_PARAM;   /* half-word aligned */
    flash_unlock();
    FLASH_CR |= FLASH_CR_PG;
    for (uint32_t i = 0; i < len; i += 2) {
        *(volatile uint16_t *)(uintptr_t)(addr + i) =
            (uint16_t)(data[i] | (uint16_t)(data[i + 1] << 8));
        while (FLASH_SR & FLASH_SR_BSY) { }
    }
    FLASH_CR &= ~FLASH_CR_PG;
    return BL_OK;
}

bl_status_t stm32f1_flash_read(uint32_t addr, uint8_t *data, uint32_t len)
{
    const uint8_t *src = (const uint8_t *)(uintptr_t)addr;
    for (uint32_t i = 0; i < len; i++) data[i] = src[i];
    return BL_OK;
}

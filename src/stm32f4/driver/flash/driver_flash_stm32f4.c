/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_flash_stm32f4.c
 * \brief STM32F4 embedded flash (FPEC): unlock, sector erase, 32-bit word program.
 *        Reads are memory-mapped at 0x08000000.
 */
#include "mcu.h"
#include "driver_flash_stm32f4.h"

/* STM32F405 sector base addresses (16/16/16/16/64/128*7 KB). */
static const uint32_t k_sector_base[] = {
    0x08000000, 0x08004000, 0x08008000, 0x0800C000, 0x08010000, 0x08020000,
    0x08040000, 0x08060000, 0x08080000, 0x080A0000, 0x080C0000, 0x080E0000,
    0x08100000 /* end */
};
#define N_SECTORS (sizeof(k_sector_base)/sizeof(k_sector_base[0]) - 1)

static int sector_of(uint32_t addr)
{
    for (unsigned i = 0; i < N_SECTORS; i++)
        if (addr >= k_sector_base[i] && addr < k_sector_base[i + 1]) return (int)i;
    return -1;
}

static void flash_unlock(void)
{
    if (FLASH->CR & FLASH_CR_LOCK) {
        FLASH->KEYR = 0x45670123u;
        FLASH->KEYR = 0xCDEF89ABu;
    }
}

void stm32f4_flash_init(void) { flash_unlock(); }

bl_status_t stm32f4_flash_erase(uint32_t addr, uint32_t len)
{
    int s0 = sector_of(addr), s1 = sector_of(addr + len - 1);
    if (s0 < 0 || s1 < 0) return BL_ERR_RANGE;
    flash_unlock();
    for (int s = s0; s <= s1; s++) {
        while (FLASH->SR & FLASH_SR_BSY) { }
        FLASH->CR &= ~FLASH_CR_SNB;
        FLASH->CR |= FLASH_CR_SER | (uint32_t)(s << FLASH_CR_SNB_Pos)
                   | (2u << FLASH_CR_PSIZE_Pos);          /* x32 */
        FLASH->CR |= FLASH_CR_STRT;
        while (FLASH->SR & FLASH_SR_BSY) { }
        FLASH->CR &= ~FLASH_CR_SER;
    }
    return BL_OK;
}

bl_status_t stm32f4_flash_write(uint32_t addr, const uint8_t *data, uint32_t len)
{
    if ((addr & 3u) || (len & 3u)) return BL_ERR_PARAM;
    flash_unlock();
    FLASH->CR &= ~FLASH_CR_PSIZE;
    FLASH->CR |= (2u << FLASH_CR_PSIZE_Pos) | FLASH_CR_PG;    /* x32 program */
    for (uint32_t i = 0; i < len; i += 4) {
        uint32_t w = (uint32_t)data[i] | ((uint32_t)data[i+1] << 8)
                   | ((uint32_t)data[i+2] << 16) | ((uint32_t)data[i+3] << 24);
        *(volatile uint32_t *)(uintptr_t)(addr + i) = w;
        while (FLASH->SR & FLASH_SR_BSY) { }
    }
    FLASH->CR &= ~FLASH_CR_PG;
    return BL_OK;
}

bl_status_t stm32f4_flash_read(uint32_t addr, uint8_t *data, uint32_t len)
{
    const uint8_t *src = (const uint8_t *)(uintptr_t)addr;
    for (uint32_t i = 0; i < len; i++) data[i] = src[i];
    return BL_OK;
}

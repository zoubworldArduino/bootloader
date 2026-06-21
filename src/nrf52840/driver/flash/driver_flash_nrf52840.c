/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_flash_nrf52840.c
 * \brief nRF52840 NVMC self-programming. The 1 MB internal flash is memory-mapped
 *        at 0x00000000 and read directly. To write, enable WEN and store 32-bit
 *        words into the mapped flash, waiting NVMC.READY between words. To erase,
 *        enable EEN and write the page address to NVMC.ERASEPAGE (4096-byte page).
 *        Return to read mode (CONFIG=REN) when done.
 */
#include "mcu.h"
#include "driver_flash_nrf52840.h"

static void nvmc_wait_ready(void) { while (NVMC_READY == 0u) { } }

void nrf52840_flash_init(void)
{
    NVMC_CONFIG = NVMC_CONFIG_REN;
    nvmc_wait_ready();
}

bl_status_t nrf52840_flash_erase(uint32_t addr, uint32_t len)
{
    if (len == 0u) return BL_OK;
    /* Round down to the page the range starts in, walk page by page. */
    uint32_t first = addr & ~(NRF52840_PAGE_SIZE - 1u);
    uint32_t last  = (addr + len - 1u) & ~(NRF52840_PAGE_SIZE - 1u);

    NVMC_CONFIG = NVMC_CONFIG_EEN;
    nvmc_wait_ready();
    for (uint32_t p = first; p <= last; p += NRF52840_PAGE_SIZE) {
        NVMC_ERASEPAGE = p;
        nvmc_wait_ready();
    }
    NVMC_CONFIG = NVMC_CONFIG_REN;
    nvmc_wait_ready();
    return BL_OK;
}

bl_status_t nrf52840_flash_write(uint32_t addr, const uint8_t *data, uint32_t len)
{
    if ((addr & 3u) || (len & 3u)) return BL_ERR_PARAM;

    NVMC_CONFIG = NVMC_CONFIG_WEN;
    nvmc_wait_ready();
    for (uint32_t i = 0; i < len; i += 4) {
        uint32_t w = (uint32_t)data[i] | ((uint32_t)data[i+1] << 8)
                   | ((uint32_t)data[i+2] << 16) | ((uint32_t)data[i+3] << 24);
        *(volatile uint32_t *)(uintptr_t)(addr + i) = w;
        nvmc_wait_ready();
    }
    NVMC_CONFIG = NVMC_CONFIG_REN;
    nvmc_wait_ready();
    return BL_OK;
}

bl_status_t nrf52840_flash_read(uint32_t addr, uint8_t *data, uint32_t len)
{
    const uint8_t *src = (const uint8_t *)(uintptr_t)addr;
    for (uint32_t i = 0; i < len; i++) data[i] = src[i];
    return BL_OK;
}

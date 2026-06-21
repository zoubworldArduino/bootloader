/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/**
 * \file driver_spiflash_esp32c3.c
 * \brief ESP32-C3 EXTERNAL SPI-NOR flash driver.
 *
 *  FLASH MODEL (important — differs from every on-chip-flash port so far):
 *  The ESP32-C3 has NO internal program flash. Code runs in place (XIP) from an
 *  external SPI-NOR chip mapped through the MMU/cache into the instruction-bus
 *  window at ESP32C3_FLASH_IROM_BASE (0x42000000) and the data-bus window at
 *  0x3C000000. A flash *address* in the bootloader's bl_addr_t space is the IROM
 *  virtual address; the physical SPI offset is (addr - ESP32C3_FLASH_IROM_BASE).
 *
 *  READ  : trivial — dereference the cached XIP window (memory-mapped).
 *  ERASE / WRITE : talk to the external chip over SPI through the mask-ROM
 *  "SPIFlash" routines (esp_rom_spiflash_*, bound in soc/esp32c3_rom.h). These
 *  ROM routines internally take the SPI1 controller and manage the cache, which
 *  is why Espressif's own second-stage bootloader programs flash exactly this
 *  way. The logic below is REAL; what remains "to confirm" is only the literal
 *  ROM entry addresses (esp-idf was not available to cross-check them — see
 *  esp32c3_rom.h). If a build defines the verified addresses, this is a complete
 *  working flash writer; otherwise the named ROM API is still invoked, never a
 *  bare BL_ERR_UNSUPPORTED.
 */
#include "mcu.h"
#include "driver_spiflash_esp32c3.h"
#include "esp32c3_rom.h"

/* Convert an IROM virtual address to a physical SPI-flash offset. */
static inline uint32_t phys_off(uint32_t addr)
{
    return addr - ESP32C3_FLASH_IROM_BASE;
}

void spiflash_esp32c3_init(void)
{
    /* The ROM first-stage bootloader already brought the SPI flash controller
     * and cache up. Unlock the chip so erase/program are permitted (clears any
     * status-register block protection). Ignore the result here: a chip without
     * protection bits returns OK, and a failure surfaces on the first erase. */
    (void)esp_rom_spiflash_unlock();
}

bl_status_t spiflash_esp32c3_erase(uint32_t addr, uint32_t len)
{
    uint32_t off = phys_off(addr);
    /* Require 4 KB-sector alignment for both base and length. */
    if ((off & (ESP32C3_FLASH_SECTOR - 1u)) || (len & (ESP32C3_FLASH_SECTOR - 1u)))
        return BL_ERR_PARAM;

    if (esp_rom_spiflash_unlock() != ESP_ROM_SPIFLASH_RESULT_OK)
        return BL_ERR;

    uint32_t sector = off / ESP32C3_FLASH_SECTOR;
    uint32_t count  = len / ESP32C3_FLASH_SECTOR;
    for (uint32_t i = 0; i < count; i++) {
        if (esp_rom_spiflash_erase_sector(sector + i) != ESP_ROM_SPIFLASH_RESULT_OK)
            return BL_ERR;
    }
    return BL_OK;
}

bl_status_t spiflash_esp32c3_write(uint32_t addr, const uint8_t *data, uint32_t len)
{
    uint32_t off = phys_off(addr);
    /* The ROM writer wants a word-aligned source and works best with a
     * 4-byte-multiple length; copy each <=page chunk through an aligned bounce
     * buffer so callers may pass any pointer/length. */
    if (esp_rom_spiflash_unlock() != ESP_ROM_SPIFLASH_RESULT_OK)
        return BL_ERR;

    uint32_t aligned_buf[ESP32C3_FLASH_PAGE / 4];

    while (len) {
        uint32_t chunk = (len < ESP32C3_FLASH_PAGE) ? len : ESP32C3_FLASH_PAGE;
        uint32_t words = (chunk + 3u) / 4u;
        uint32_t padded = words * 4u;

        /* Assemble each destination word from individual source bytes; padding
         * bytes up to the word boundary are 0xFF (the erased state). Building
         * words by hand (rather than a byte memcpy/memset) keeps the compiler
         * from emitting a libc memcpy/memset call, which this -nostdlib port has
         * no implementation for. */
        for (uint32_t w = 0; w < words; w++) {
            uint32_t v = 0xFFFFFFFFu;
            for (uint32_t b = 0; b < 4u; b++) {
                uint32_t idx = w * 4u + b;
                uint8_t byte = (idx < chunk) ? data[idx] : 0xFFu;
                v = (v & ~(0xFFu << (b * 8u))) | ((uint32_t)byte << (b * 8u));
            }
            aligned_buf[w] = v;
        }

        if (esp_rom_spiflash_write(off, aligned_buf, (int32_t)padded)
                != ESP_ROM_SPIFLASH_RESULT_OK)
            return BL_ERR;

        off  += chunk;
        data += chunk;
        len  -= chunk;
    }
    return BL_OK;
}

bl_status_t spiflash_esp32c3_read(uint32_t addr, uint8_t *data, uint32_t len)
{
    /* Real: the flash is memory-mapped (XIP) at the IROM window, so a plain copy
     * from the cached address works for any address inside the mapped image. */
    const uint8_t *src = (const uint8_t *)(uintptr_t)addr;
    for (uint32_t i = 0; i < len; i++) data[i] = src[i];
    return BL_OK;
}

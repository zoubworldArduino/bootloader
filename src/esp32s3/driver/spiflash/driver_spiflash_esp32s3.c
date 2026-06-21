/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/**
 * \file driver_spiflash_esp32s3.c
 * \brief ESP32-S3 EXTERNAL SPI-NOR flash driver.
 *
 *  FLASH MODEL (same family as the ESP32-C3 port):
 *  The ESP32-S3 has NO internal program flash. Code runs in place (XIP) from an
 *  external SPI-NOR chip mapped through the MMU/cache into the instruction-bus
 *  window at ESP32S3_FLASH_IROM_BASE (0x42000000) and the data-bus window at
 *  0x3C000000. A flash *address* in the bootloader's bl_addr_t space is the IROM
 *  virtual address; the physical SPI offset is (addr - ESP32S3_FLASH_IROM_BASE).
 *
 *  READ  : trivial — dereference the cached XIP window (memory-mapped).
 *  ERASE / WRITE : require talking to the external chip via the ROM SPIFlash
 *  routines (esp_rom_spiflash_erase_sector / esp_rom_spiflash_write), because
 *  driving SPI while executing from the SAME flash needs the instruction cache
 *  DISABLED and the routine resident in IRAM. On the DUAL-CORE S3 the APP core
 *  must also be parked so it does not fetch from the disabled cache.
 *
 *  This file shows the INTENDED ROM-routine code path (guarded by
 *  BL_ESP32S3_HAVE_ROM_FLASH, off by default) but ships a HONEST, DOCUMENTED STUB
 *  for erase/write: without the Xtensa toolchain + esp-idf ROM .ld this port does
 *  NOT link, so the default bodies return BL_ERR_UNSUPPORTED rather than pretend
 *  to program flash. Read is fully real. Mirrors driver_spiflash_esp32c3.c.
 *
 *  To make this a real writer on hardware (with esp-idf): define
 *  BL_ESP32S3_HAVE_ROM_FLASH, ensure this object is linked into IRAM, and quiesce
 *  the APP core. Physical offset = addr - ESP32S3_FLASH_IROM_BASE.
 */
#include "mcu.h"
#include "driver_spiflash_esp32s3.h"

#if defined(BL_ESP32S3_HAVE_ROM_FLASH)
#  include "esp32s3_rom.h"
#endif

void spiflash_esp32s3_init(void)
{
    /* Nothing to do for read-only/XIP use; the ROM bootloader already brought the
     * SPI flash controller and cache up. A real writer would cache its sector
     * geometry / unlock the chip here. */
}

bl_status_t spiflash_esp32s3_erase(uint32_t addr, uint32_t len)
{
#if defined(BL_ESP32S3_HAVE_ROM_FLASH)
    uint32_t phys  = addr - ESP32S3_FLASH_IROM_BASE;
    uint32_t first = phys / ESP32S3_FLASH_SECTOR;
    uint32_t last  = (phys + len - 1u) / ESP32S3_FLASH_SECTOR;
    Cache_Disable_ICache();
    bl_status_t st = BL_OK;
    for (uint32_t s = first; s <= last; s++) {
        if (esp_rom_spiflash_erase_sector(s) != 0) { st = BL_ERR; break; }
    }
    Cache_Enable_ICache(1u);
    return st;
#else
    (void)addr; (void)len;
    /* TODO(HW): esp_rom_spiflash_erase_sector() per 4 KB sector, cache disabled,
     * APP core parked. Physical sector = (addr - ESP32S3_FLASH_IROM_BASE)/4096. */
    return BL_ERR_UNSUPPORTED;
#endif
}

bl_status_t spiflash_esp32s3_write(uint32_t addr, const uint8_t *data, uint32_t len)
{
#if defined(BL_ESP32S3_HAVE_ROM_FLASH)
    uint32_t phys = addr - ESP32S3_FLASH_IROM_BASE;
    Cache_Disable_ICache();
    bl_status_t st = (esp_rom_spiflash_write(phys, (const uint32_t *)data, len) == 0)
                         ? BL_OK : BL_ERR;
    Cache_Enable_ICache(1u);
    return st;
#else
    (void)addr; (void)data; (void)len;
    /* TODO(HW): esp_rom_spiflash_write(phys_off, data, len) with cache disabled. */
    return BL_ERR_UNSUPPORTED;
#endif
}

bl_status_t spiflash_esp32s3_read(uint32_t addr, uint8_t *data, uint32_t len)
{
    /* Real: the flash is memory-mapped (XIP) at the IROM window, so a plain copy
     * from the cached address works for any address inside the mapped image. */
    const uint8_t *src = (const uint8_t *)(uintptr_t)addr;
    for (uint32_t i = 0; i < len; i++) data[i] = src[i];
    return BL_OK;
}

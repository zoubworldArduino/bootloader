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
 *  ERASE / WRITE : require talking to the external chip over SPI, which on
 *  ESP32-C3 is normally done through the ROM "SPIFlash" routines
 *  (esp_rom_spiflash_erase_sector / esp_rom_spiflash_write), because driving the
 *  SPI1 controller directly while also executing from the same flash needs the
 *  cache to be disabled and the routines to run from IRAM. That ROM-glue is
 *  board/ROM-revision specific and out of scope for a toolchain-only port.
 *
 *  => This file ships a HONEST, DOCUMENTED STUB for erase/write: the real code
 *     path is named below so a HW bring-up can drop it in, but erase/write return
 *     BL_ERR_UNSUPPORTED rather than pretend to program flash. Read is fully real.
 *
 *  To make this a real writer on hardware, replace the bodies of
 *  spiflash_esp32c3_erase/write with calls into the ROM SPIFlash API (declared in
 *  esp-idf's rom/spi_flash.h), wrapped by Cache_Read_Disable/Enable and run from
 *  IRAM. Physical offset = addr - ESP32C3_FLASH_IROM_BASE.
 */
#include "mcu.h"
#include "driver_spiflash_esp32c3.h"

void spiflash_esp32c3_init(void)
{
    /* Nothing to do for read-only/XIP use; the ROM bootloader already brought the
     * SPI flash controller and cache up. A real writer would cache its sector
     * geometry / unlock the chip here. */
}

bl_status_t spiflash_esp32c3_erase(uint32_t addr, uint32_t len)
{
    (void)addr; (void)len;
    /* TODO(HW): esp_rom_spiflash_erase_sector() over each 4 KB sector in range,
     * with cache disabled. Physical sector = (addr - ESP32C3_FLASH_IROM_BASE)/4096. */
    return BL_ERR_UNSUPPORTED;
}

bl_status_t spiflash_esp32c3_write(uint32_t addr, const uint8_t *data, uint32_t len)
{
    (void)addr; (void)data; (void)len;
    /* TODO(HW): esp_rom_spiflash_write(phys_off, data, len) with cache disabled. */
    return BL_ERR_UNSUPPORTED;
}

bl_status_t spiflash_esp32c3_read(uint32_t addr, uint8_t *data, uint32_t len)
{
    /* Real: the flash is memory-mapped (XIP) at the IROM window, so a plain copy
     * from the cached address works for any address inside the mapped image. */
    const uint8_t *src = (const uint8_t *)(uintptr_t)addr;
    for (uint32_t i = 0; i < len; i++) data[i] = src[i];
    return BL_OK;
}

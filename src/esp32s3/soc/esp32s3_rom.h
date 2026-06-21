/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file esp32s3_rom.h
 * \brief CLEAN-ROOM declarations of the ESP32-S3 mask-ROM SPI-flash routines used
 *        to erase/program the EXTERNAL SPI-NOR flash, plus the cache enable/disable
 *        helpers those routines need.
 *
 *  These symbols live in the ESP32-S3 silicon mask ROM at fixed addresses and are
 *  normally declared by esp-idf's <esp_rom/spi_flash.h> / <rom/cache.h>. esp-idf is
 *  NOT installed here, so we declare the prototypes ourselves (clean-room, from the
 *  public ROM API surface). On a real build against esp-idf, replace this header
 *  with the official ones.
 *
 *  IMPORTANT (why a stub in the .c): while executing in place (XIP) from the SAME
 *  external flash that we want to erase/write, the cache MUST be disabled, and the
 *  ROM routine + its callers MUST be resident in internal RAM (IRAM). Setting that
 *  up correctly (Cache_Disable_ICache / Cache_Enable_ICache around the call, both
 *  cores quiesced on a dual-core S3) is ROM-revision/board specific and out of
 *  scope for a toolchain-only port — see driver_spiflash_esp32s3.c.
 *
 *  Linkage: these are plain C functions exported by the ROM; on a real link the
 *  addresses come from the esp-idf ROM `.ld` (e.g. esp32s3.rom.ld). Here they are
 *  declared but unresolved (the port does not link).
 */
#ifndef ESP32S3_ROM_H
#define ESP32S3_ROM_H

#include <stdint.h>

/* ROM SPIFlash API (subset). Offsets are PHYSICAL flash offsets (not XIP vaddr). */
typedef int esp_rom_spiflash_result_t;          /* 0 = OK, !=0 = error           */

/** Erase one 4 KB sector at the given physical sector number. */
esp_rom_spiflash_result_t esp_rom_spiflash_erase_sector(uint32_t sector_number);

/** Program \p len bytes at physical \p dest_addr from \p src (4-byte aligned). */
esp_rom_spiflash_result_t esp_rom_spiflash_write(uint32_t dest_addr,
                                                 const uint32_t *src,
                                                 uint32_t len);

/** Read \p len bytes from physical \p src_addr into \p dest. */
esp_rom_spiflash_result_t esp_rom_spiflash_read(uint32_t src_addr,
                                                uint32_t *dest,
                                                uint32_t len);

/* MMU/cache helpers — the SPIFlash routines require the instruction cache to be
 * disabled while the flash is being erased/programmed (both PRO and APP cores on
 * the dual-core S3). Declared clean-room from the public ROM/cache API. */
void Cache_Disable_ICache(void);
void Cache_Enable_ICache(uint32_t autoload);

#endif /* ESP32S3_ROM_H */

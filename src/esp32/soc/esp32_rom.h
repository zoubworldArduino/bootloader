/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file esp32_rom.h
 * \brief CLEAN-ROOM declarations of the ESP32 (original) mask-ROM SPI-flash
 *        routines used to erase/program the EXTERNAL SPI-NOR flash, plus the
 *        cache enable/disable helpers those routines need.
 *
 *  These symbols live in the ESP32 silicon mask ROM at fixed addresses and are
 *  normally declared by esp-idf's <esp_rom/spi_flash.h> / <rom/cache.h>. esp-idf
 *  is NOT installed here, so we declare the prototypes ourselves (clean-room,
 *  from the public ROM API surface). On a real build against esp-idf, replace
 *  this header with the official ones (and pin the ESP32 rom .ld addresses).
 *
 *  IMPORTANT (why a stub in the .c): while executing in place (XIP) from the SAME
 *  external flash that we want to erase/write, the cache MUST be disabled, and the
 *  ROM routine + its callers MUST be resident in internal RAM (IRAM). On the
 *  DUAL-CORE ESP32 the APP cpu (core 1) must also be quiesced so it does not fetch
 *  from the disabled cache. Setting that up correctly is ROM-revision/board
 *  specific and out of scope for a toolchain-only port — see
 *  driver_spiflash_esp32.c.
 */
#ifndef ESP32_ROM_H
#define ESP32_ROM_H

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
 * disabled while the flash is being erased/programmed. On the original ESP32 the
 * ROM cache API is per-core (Cache_Read_Disable/Enable(cpu)); declared clean-room
 * from the public ROM/cache API. */
void Cache_Read_Disable(uint32_t cpu);
void Cache_Read_Enable(uint32_t cpu);

#endif /* ESP32_ROM_H */

/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file esp32c3_rom.h
 * \brief ESP32-C3 mask-ROM "SPIFlash" routine bindings (clean-room).
 *
 *  The ESP32-C3 has NO internal program flash: code is executed in place (XIP)
 *  from an external SPI-NOR chip. Erasing/programming that chip while running
 *  from it is done through routines burned into the chip's mask ROM, which
 *  Espressif exposes by name from esp-idf's linker fragment
 *  components/esp_rom/esp32c3/ld/esp32c3.rom.ld. This header binds those names to
 *  their ROM entry addresses as plain function pointers, the same precedent used
 *  for the RP2040 bootrom lookup in this tree.
 *
 *  HONESTY / VERIFICATION STATUS
 *  ----------------------------------------------------------------------------
 *  esp-idf is NOT installed on the build machine, so the literal addresses below
 *  could not be cross-checked against esp32c3.rom.ld. They are BEST-EFFORT values
 *  from the public ESP32-C3 ROM API table and MUST be verified before any HW
 *  bring-up. Each one is overridable from the build (e.g. -DESP_ROM_SPIFLASH_
 *  ERASE_SECTOR_ADDR=0x...) so a verified value can be injected without editing
 *  this file. The call sites in driver_spiflash_esp32c3.c are REAL (they invoke
 *  these pointers and honour their return codes) — only the address literals are
 *  the "to confirm" part, NOT the program/erase logic.
 *
 *  ROM ABI (esp-idf rom/spi_flash.h):
 *    typedef enum { ESP_ROM_SPIFLASH_RESULT_OK, _ERR, _TIMEOUT } result_t;
 *    result_t esp_rom_spiflash_unlock(void);
 *    result_t esp_rom_spiflash_erase_sector(uint32_t sector_number);
 *    result_t esp_rom_spiflash_write(uint32_t dest_addr,
 *                                    const uint32_t *src, int32_t len_bytes);
 *    result_t esp_rom_spiflash_read (uint32_t src_addr,
 *                                    uint32_t *dest, int32_t len_bytes);
 *  Addresses passed to these are PHYSICAL SPI-flash offsets (0-based), not XIP
 *  virtual addresses. sector_number is a 4 KB sector index (phys_off / 4096).
 */
#ifndef ESP32C3_ROM_H
#define ESP32C3_ROM_H

#include <stdint.h>

/* ROM SPIFlash result codes (esp-idf rom/spi_flash.h). */
typedef enum {
    ESP_ROM_SPIFLASH_RESULT_OK      = 0,
    ESP_ROM_SPIFLASH_RESULT_ERR     = 1,
    ESP_ROM_SPIFLASH_RESULT_TIMEOUT = 2,
} esp_rom_spiflash_result_t;

/*
 * Mask-ROM entry addresses — BEST-EFFORT, TO BE CONFIRMED against
 * esp-idf/components/esp_rom/esp32c3/ld/esp32c3.rom.ld. Override from the build
 * with -D<NAME>=0x... once a verified value is known.
 */
#ifndef ESP_ROM_SPIFLASH_UNLOCK_ADDR
#  define ESP_ROM_SPIFLASH_UNLOCK_ADDR        0x40000140u   /* esp_rom_spiflash_unlock        (CONFIRM) */
#endif
#ifndef ESP_ROM_SPIFLASH_ERASE_SECTOR_ADDR
#  define ESP_ROM_SPIFLASH_ERASE_SECTOR_ADDR  0x40000138u   /* esp_rom_spiflash_erase_sector  (CONFIRM) */
#endif
#ifndef ESP_ROM_SPIFLASH_WRITE_ADDR
#  define ESP_ROM_SPIFLASH_WRITE_ADDR         0x40000144u   /* esp_rom_spiflash_write         (CONFIRM) */
#endif
#ifndef ESP_ROM_SPIFLASH_READ_ADDR
#  define ESP_ROM_SPIFLASH_READ_ADDR          0x40000148u   /* esp_rom_spiflash_read          (CONFIRM) */
#endif

/* Function-pointer typedefs matching the ROM ABI above. */
typedef esp_rom_spiflash_result_t (*esp_rom_spiflash_unlock_fn)(void);
typedef esp_rom_spiflash_result_t (*esp_rom_spiflash_erase_sector_fn)(uint32_t sector_number);
typedef esp_rom_spiflash_result_t (*esp_rom_spiflash_write_fn)(uint32_t dest_addr,
                                                               const uint32_t *src,
                                                               int32_t len_bytes);
typedef esp_rom_spiflash_result_t (*esp_rom_spiflash_read_fn)(uint32_t src_addr,
                                                              uint32_t *dest,
                                                              int32_t len_bytes);

/* Named bindings to the ROM entry points (cast the literal address to the ABI). */
#define esp_rom_spiflash_unlock \
    ((esp_rom_spiflash_unlock_fn)(uintptr_t)ESP_ROM_SPIFLASH_UNLOCK_ADDR)
#define esp_rom_spiflash_erase_sector \
    ((esp_rom_spiflash_erase_sector_fn)(uintptr_t)ESP_ROM_SPIFLASH_ERASE_SECTOR_ADDR)
#define esp_rom_spiflash_write \
    ((esp_rom_spiflash_write_fn)(uintptr_t)ESP_ROM_SPIFLASH_WRITE_ADDR)
#define esp_rom_spiflash_read \
    ((esp_rom_spiflash_read_fn)(uintptr_t)ESP_ROM_SPIFLASH_READ_ADDR)

#endif /* ESP32C3_ROM_H */

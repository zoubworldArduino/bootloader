/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file driver_spiflash_esp32s3.h \brief ESP32-S3 EXTERNAL SPI-NOR flash access
 *  (4 KB sector erase, 256 B page program). Read is via the XIP cache window;
 *  erase/write go through the ROM SPIFlash routines (cache disabled, IRAM). */
#ifndef DRIVER_SPIFLASH_ESP32S3_H
#define DRIVER_SPIFLASH_ESP32S3_H
#include "bl_types.h"
void        spiflash_esp32s3_init(void);
bl_status_t spiflash_esp32s3_erase(uint32_t addr, uint32_t len);
bl_status_t spiflash_esp32s3_write(uint32_t addr, const uint8_t *data, uint32_t len);
bl_status_t spiflash_esp32s3_read (uint32_t addr, uint8_t *data, uint32_t len);
#endif

/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/** \file driver_flash_efm32gg.h \brief EFM32GG MSC flash (4 KB page erase, word program). */
#ifndef DRIVER_FLASH_EFM32GG_H
#define DRIVER_FLASH_EFM32GG_H
#include "bl_types.h"
void        efm32gg_flash_init(void);
bl_status_t efm32gg_flash_erase(uint32_t addr, uint32_t len);
bl_status_t efm32gg_flash_write(uint32_t addr, const uint8_t *data, uint32_t len);
bl_status_t efm32gg_flash_read (uint32_t addr, uint8_t *data, uint32_t len);
#endif

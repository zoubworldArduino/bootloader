/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file driver_flash_ch32.h \brief CH32V307 FLASH (16-bit program, 4KB page erase). */
#ifndef DRIVER_FLASH_CH32_H
#define DRIVER_FLASH_CH32_H
#include "bl_types.h"
void        ch32_flash_init(void);
bl_status_t ch32_flash_erase(uint32_t addr, uint32_t len);
bl_status_t ch32_flash_write(uint32_t addr, const uint8_t *data, uint32_t len);
bl_status_t ch32_flash_read (uint32_t addr, uint8_t *data, uint32_t len);
#endif

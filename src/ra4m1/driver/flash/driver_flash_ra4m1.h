/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/** \file driver_flash_ra4m1.h \brief RA4M1 FACI/FCU code-flash (2 KB block erase, 8-byte program). */
#ifndef DRIVER_FLASH_RA4M1_H
#define DRIVER_FLASH_RA4M1_H
#include "bl_types.h"
void        ra4m1_flash_init(void);
bl_status_t ra4m1_flash_erase(uint32_t addr, uint32_t len);
bl_status_t ra4m1_flash_write(uint32_t addr, const uint8_t *data, uint32_t len);
bl_status_t ra4m1_flash_read (uint32_t addr, uint8_t *data, uint32_t len);
#endif

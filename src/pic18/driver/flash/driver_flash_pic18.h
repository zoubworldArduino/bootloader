/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file driver_flash_pic18.h \brief PIC18 self-program flash (TBLWT + EECON). */
#ifndef DRIVER_FLASH_PIC18_H
#define DRIVER_FLASH_PIC18_H
#include "bl_types.h"
void        pic18_flash_init(void);
bl_status_t pic18_flash_erase(uint32_t addr, uint32_t len);
bl_status_t pic18_flash_write(uint32_t addr, const uint8_t *data, uint32_t len);
bl_status_t pic18_flash_read (uint32_t addr, uint8_t *data, uint32_t len);
#endif

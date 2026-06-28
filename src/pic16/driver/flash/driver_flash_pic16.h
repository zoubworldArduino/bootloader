/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file driver_flash_pic16.h \brief PIC16F1 self-program flash (NVMCON + 0x55/0xAA). */
#ifndef DRIVER_FLASH_PIC16_H
#define DRIVER_FLASH_PIC16_H
#include "bl_types.h"
void        pic16_flash_init(void);
bl_status_t pic16_flash_erase(uint32_t addr, uint32_t len);
bl_status_t pic16_flash_write(uint32_t addr, const uint8_t *data, uint32_t len);
bl_status_t pic16_flash_read (uint32_t addr, uint8_t *data, uint32_t len);
#endif

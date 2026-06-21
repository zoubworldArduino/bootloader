/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/** \file driver_flash_tm4c123.h \brief TM4C123 TI flash controller (FMA/FMD/FMC: 1 KB page erase, word program). */
#ifndef DRIVER_FLASH_TM4C123_H
#define DRIVER_FLASH_TM4C123_H
#include "bl_types.h"
void        tm4c123_flash_init(void);
bl_status_t tm4c123_flash_erase(uint32_t addr, uint32_t len);
bl_status_t tm4c123_flash_write(uint32_t addr, const uint8_t *data, uint32_t len);
bl_status_t tm4c123_flash_read (uint32_t addr, uint8_t *data, uint32_t len);
#endif

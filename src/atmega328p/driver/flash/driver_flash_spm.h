/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_flash_spm.h
 * \brief ATmega self-programming flash (SPM). Backs hal_flash_*; page = SPM_PAGESIZE.
 *        Must run from the boot section (NRWW). Harvard: reads go via pgmspace.
 */
#ifndef DRIVER_FLASH_SPM_H
#define DRIVER_FLASH_SPM_H

#include "bl_types.h"

void        avr_flash_init(void);
bl_status_t avr_flash_erase(uint32_t addr, uint32_t len);
bl_status_t avr_flash_write(uint32_t addr, const uint8_t *data, uint32_t len);
bl_status_t avr_flash_read (uint32_t addr, uint8_t *data, uint32_t len);

#endif /* DRIVER_FLASH_SPM_H */

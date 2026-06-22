/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_flash_nvm.h
 * \brief ATxmega self-program flash via the NVM controller (NOT the ATmega SPM
 *        instruction — <avr/boot.h> rejects XMEGA). Backs hal_flash_*; page =
 *        SPM_PAGESIZE (256 B on 32/64, 512 B on 128/192/256/384). Flash > 64 KB
 *        is reached with FAR addressing through NVM_ADDR2 / RAMPZ.
 *
 *        Same avr_flash_* contract as the ATmega SPM driver, so the shared
 *        hal_avr.c and the whole arch-agnostic core run unchanged.
 */
#ifndef DRIVER_FLASH_NVM_H
#define DRIVER_FLASH_NVM_H

#include "bl_types.h"

void        avr_flash_init(void);
bl_status_t avr_flash_erase(uint32_t addr, uint32_t len);
bl_status_t avr_flash_write(uint32_t addr, const uint8_t *data, uint32_t len);
bl_status_t avr_flash_read (uint32_t addr, uint8_t *data, uint32_t len);

#endif /* DRIVER_FLASH_NVM_H */

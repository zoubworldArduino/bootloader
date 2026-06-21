/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_flash_nvmctrl_dx.h
 * \brief Modern-AVR (AVR Dx) NVMCTRL self-programming flash driver.
 *
 * Unlike the classic ATmega SPM path, AVR Dx parts program flash through the NVMCTRL
 * peripheral: the page buffer is filled by ordinary stores into the memory-mapped
 * flash window, then a CCP-protected command (FLPER erase / FLWR write) is issued.
 * Page = PROGMEM_PAGE_SIZE. Reads use the mapped flash window directly (no LPM).
 *
 * NOTE: written from the AVR Dx datasheet conventions; register sequence to be
 * confirmed on real silicon (toolchain here is avr-gcc 7.3.0, which predates the part).
 */
#ifndef DRIVER_FLASH_NVMCTRL_DX_H
#define DRIVER_FLASH_NVMCTRL_DX_H

#include "bl_types.h"

void        avrdx_flash_init(void);
bl_status_t avrdx_flash_erase(uint32_t addr, uint32_t len);
bl_status_t avrdx_flash_write(uint32_t addr, const uint8_t *data, uint32_t len);
bl_status_t avrdx_flash_read (uint32_t addr, uint8_t *data, uint32_t len);

#endif /* DRIVER_FLASH_NVMCTRL_DX_H */

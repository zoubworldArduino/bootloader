/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_flash_avrxmega3.h
 * \brief NVMCTRL self-programming flash API for the avrxmega3 modern-AVR group.
 *
 * Two IP variants implement this contract, selected by the device .mk:
 *   - driver_flash_nvmctrl_mega0.c : megaAVR-0 NVMCTRL (CMD = PAGEERASE / PAGEWRITE,
 *     FBUSY status). Page = 128 B (PROGMEM_PAGE_SIZE).
 *   - driver_flash_nvmctrl_dx.c    : AVR Dx NVMCTRL (CMD = FLPER / FLWR, FLBUSY/EEBUSY
 *     status, FLMAP window for >64 KB parts). Page = 512 B.
 *
 * Both fill the page buffer by ordinary stores into the memory-mapped flash window at
 * MAPPED_PROGMEM_START, then issue a CCP-protected command. Reads use the mapped
 * window directly (no LPM).
 */
#ifndef DRIVER_FLASH_AVRXMEGA3_H
#define DRIVER_FLASH_AVRXMEGA3_H

#include "bl_types.h"

void        avrxmega3_flash_init(void);
bl_status_t avrxmega3_flash_erase(uint32_t addr, uint32_t len);
bl_status_t avrxmega3_flash_write(uint32_t addr, const uint8_t *data, uint32_t len);
bl_status_t avrxmega3_flash_read (uint32_t addr, uint8_t *data, uint32_t len);

#endif /* DRIVER_FLASH_AVRXMEGA3_H */

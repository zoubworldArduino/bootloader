/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/** \file driver_flash_nrf52840.h \brief nRF52840 NVMC flash (page erase, word program). */
#ifndef DRIVER_FLASH_NRF52840_H
#define DRIVER_FLASH_NRF52840_H
#include "bl_types.h"
void        nrf52840_flash_init(void);
bl_status_t nrf52840_flash_erase(uint32_t addr, uint32_t len);
bl_status_t nrf52840_flash_write(uint32_t addr, const uint8_t *data, uint32_t len);
bl_status_t nrf52840_flash_read (uint32_t addr, uint8_t *data, uint32_t len);
#endif

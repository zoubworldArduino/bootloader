/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/** \file driver_flash_stm32g4.h \brief STM32G4 FPEC flash (2 KB page erase via PNB, double-word program). */
#ifndef DRIVER_FLASH_STM32G4_H
#define DRIVER_FLASH_STM32G4_H
#include "bl_types.h"
void        stm32g4_flash_init(void);
bl_status_t stm32g4_flash_erase(uint32_t addr, uint32_t len);
bl_status_t stm32g4_flash_write(uint32_t addr, const uint8_t *data, uint32_t len);
bl_status_t stm32g4_flash_read (uint32_t addr, uint8_t *data, uint32_t len);
#endif

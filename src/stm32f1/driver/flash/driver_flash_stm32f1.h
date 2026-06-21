/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/** \file driver_flash_stm32f1.h \brief STM32F1 FPEC flash (1 KB page erase, half-word program). */
#ifndef DRIVER_FLASH_STM32F1_H
#define DRIVER_FLASH_STM32F1_H
#include "bl_types.h"
void        stm32f1_flash_init(void);
bl_status_t stm32f1_flash_erase(uint32_t addr, uint32_t len);
bl_status_t stm32f1_flash_write(uint32_t addr, const uint8_t *data, uint32_t len);
bl_status_t stm32f1_flash_read (uint32_t addr, uint8_t *data, uint32_t len);
#endif

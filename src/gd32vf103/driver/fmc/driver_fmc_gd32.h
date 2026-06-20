/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file driver_fmc_gd32.h \brief GD32VF103 FMC flash (16-bit program, 1KB page erase). */
#ifndef DRIVER_FMC_GD32_H
#define DRIVER_FMC_GD32_H
#include "bl_types.h"
void        fmc_gd32_init(void);
bl_status_t fmc_gd32_erase(uint32_t addr, uint32_t len);
bl_status_t fmc_gd32_write(uint32_t addr, const uint8_t *data, uint32_t len);
bl_status_t fmc_gd32_read (uint32_t addr, uint8_t *data, uint32_t len);
#endif

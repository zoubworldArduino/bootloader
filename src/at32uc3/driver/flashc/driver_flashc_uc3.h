/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file driver_flashc_uc3.h \brief AT32UC3 FLASHC self-programming (AVR32). */
#ifndef DRIVER_FLASHC_UC3_H
#define DRIVER_FLASHC_UC3_H
#include "bl_types.h"
void        flashc_uc3_init(void);
bl_status_t flashc_uc3_erase(uint32_t addr, uint32_t len);
bl_status_t flashc_uc3_write(uint32_t addr, const uint8_t *data, uint32_t len);
bl_status_t flashc_uc3_read (uint32_t addr, uint8_t *data, uint32_t len);
#endif

/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file driver_nvm_pic32mx.h \brief PIC32MX795 NVMCON self-programming (MIPS32). */
#ifndef DRIVER_NVM_PIC32MX_H
#define DRIVER_NVM_PIC32MX_H
#include "bl_types.h"
void        nvm_pic32_init(void);
bl_status_t nvm_pic32_erase(uint32_t addr, uint32_t len);
bl_status_t nvm_pic32_write(uint32_t addr, const uint8_t *data, uint32_t len);
bl_status_t nvm_pic32_read (uint32_t addr, uint8_t *data, uint32_t len);
#endif

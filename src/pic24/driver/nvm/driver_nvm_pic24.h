/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file driver_nvm_pic24.h \brief PIC24F/H/E NVMCON self-programming (16-bit). */
#ifndef DRIVER_NVM_PIC24_H
#define DRIVER_NVM_PIC24_H
#include "bl_types.h"
void        nvm_pic24_init(void);
bl_status_t nvm_pic24_erase(uint32_t addr, uint32_t len);
bl_status_t nvm_pic24_write(uint32_t addr, const uint8_t *data, uint32_t len);
bl_status_t nvm_pic24_read (uint32_t addr, uint8_t *data, uint32_t len);
#endif

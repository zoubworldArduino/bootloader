/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file driver_nvm_dspic33ak.h \brief dsPIC33AK NVMCON self-programming (dsPIC33A core). */
#ifndef DRIVER_NVM_DSPIC33AK_H
#define DRIVER_NVM_DSPIC33AK_H
#include "bl_types.h"
void        nvm_dspic_init(void);
bl_status_t nvm_dspic_erase(uint32_t addr, uint32_t len);
bl_status_t nvm_dspic_write(uint32_t addr, const uint8_t *data, uint32_t len);
bl_status_t nvm_dspic_read (uint32_t addr, uint8_t *data, uint32_t len);
#endif

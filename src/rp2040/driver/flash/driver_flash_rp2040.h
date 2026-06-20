/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/** \file driver_flash_rp2040.h \brief RP2040 XIP QSPI self-program via bootrom functions. */
#ifndef DRIVER_FLASH_RP2040_H
#define DRIVER_FLASH_RP2040_H
#include "bl_types.h"

/** Resolve the bootrom function pointers (must run before erase/write). */
void        rp2040_flash_init(void);
/** Erase [addr,addr+len) — addr/len 4 KB-aligned. \p addr is XIP (0x10xxxxxx). */
bl_status_t rp2040_flash_erase(uint32_t addr, uint32_t len);
/** Program [addr,addr+len) — addr/len 256-byte-page aligned. */
bl_status_t rp2040_flash_write(uint32_t addr, const uint8_t *data, uint32_t len);
/** Read via XIP memory-mapped window (no ROM call needed). */
bl_status_t rp2040_flash_read (uint32_t addr, uint8_t *data, uint32_t len);
#endif

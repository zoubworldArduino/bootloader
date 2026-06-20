/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_nvmctrl_U2207.h
 * \brief ATSAMD20 NVMCTRL flash driver (IP NVMCTRL, Microchip module U2207).
 *
 * Driver layer (A): elementary self-programming flash ops backing hal_flash_*.
 * Flash is organized in rows of 4 pages: write granularity = page (64 B), erase
 * granularity = row (256 B). Shared by any CPU carrying NVMCTRL U2207.
 */
#ifndef DRIVER_NVMCTRL_U2207_H
#define DRIVER_NVMCTRL_U2207_H

#include "bl_types.h"

#define NVMCTRL_U2207_PAGE_SIZE   64u
#define NVMCTRL_U2207_ROW_SIZE    256u

/** Enable manual write and set conservative wait states. */
void        nvmctrl_u2207_init(void);
/** Erase every row overlapping [addr, addr+len). */
bl_status_t nvmctrl_u2207_erase_row(uint32_t addr, uint32_t len);
/** Program \p len bytes (page-aligned, multiple of 4) from \p data at \p addr. */
bl_status_t nvmctrl_u2207_write_page(uint32_t addr, const uint8_t *data, uint32_t len);
/** Read back from memory-mapped flash. */
bl_status_t nvmctrl_u2207_read(uint32_t addr, uint8_t *data, uint32_t len);

#endif /* DRIVER_NVMCTRL_U2207_H */

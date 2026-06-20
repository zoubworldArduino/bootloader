/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_nvmctrl_U2207.h
 * \brief SAMD21 NVMCTRL flash driver (IP NVMCTRL, Microchip module U2207).
 *
 * Driver layer (A): wraps NVMCTRL registers into elementary flash operations and
 * backs the hal_flash_* contract (\ref hal.h). SAMD21 flash is organized in rows
 * of 4 pages; erase granularity = row (256 B), write granularity = page (64 B).
 * Shared by any CPU carrying NVMCTRL U2207.
 */
#ifndef DRIVER_NVMCTRL_U2207_H
#define DRIVER_NVMCTRL_U2207_H

#include "bl_types.h"

#define NVMCTRL_U2207_PAGE_SIZE   64u    /**< Write page size (bytes).      */
#define NVMCTRL_U2207_ROW_SIZE    256u   /**< Erase row size (bytes).       */

/** Configure NVMCTRL wait states / manual write for the running clock. */
void        nvmctrl_u2207_init(void);

/** Erase the row(s) covering [addr, addr+len). addr/len row-aligned. */
bl_status_t nvmctrl_u2207_erase_row(uint32_t addr, uint32_t len);
/** Program full pages from \p data at \p addr (page-aligned). */
bl_status_t nvmctrl_u2207_write_page(uint32_t addr, const uint8_t *data, uint32_t len);
/** Direct read-back from flash (memory-mapped). */
bl_status_t nvmctrl_u2207_read(uint32_t addr, uint8_t *data, uint32_t len);

#endif /* DRIVER_NVMCTRL_U2207_H */

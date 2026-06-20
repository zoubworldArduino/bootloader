/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_nvmctrl_U2409.h
 * \brief SAMD51/SAME51 NVMCTRL flash driver (IP NVMCTRL, Microchip module U2409).
 *
 * Driver layer (A): elementary self-programming flash ops backing hal_flash_*.
 * This is a DIFFERENT IP revision from the SAMD20/SAMC21 NVMCTRL (U2207): the
 * command lives in CTRLB (not CTRLA), ADDR is a full byte address (not >>1), the
 * erase unit is an 8 KB BLOCK (not a 256 B row), and completion is signalled by
 * STATUS.READY + INTFLAG.DONE. Write granularity stays a 512 B page (manual mode).
 * Shared by any CPU carrying NVMCTRL U2409 (SAMD51, SAME51, SAME53/54).
 */
#ifndef DRIVER_NVMCTRL_U2409_H
#define DRIVER_NVMCTRL_U2409_H

#include "bl_types.h"

#define NVMCTRL_U2409_PAGE_SIZE   512u    /**< write granularity (page buffer)   */
#define NVMCTRL_U2409_BLOCK_SIZE  8192u   /**< erase granularity (16-page block)  */

/** Enable automatic wait states; controller defaults to manual write mode. */
void        nvmctrl_u2409_init(void);
/** Erase every 8 KB block overlapping [addr, addr+len). */
bl_status_t nvmctrl_u2409_erase_block(uint32_t addr, uint32_t len);
/** Program \p len bytes (page-aligned, multiple of 4) from \p data at \p addr. */
bl_status_t nvmctrl_u2409_write_page(uint32_t addr, const uint8_t *data, uint32_t len);
/** Read back from memory-mapped flash. */
bl_status_t nvmctrl_u2409_read(uint32_t addr, uint8_t *data, uint32_t len);

#endif /* DRIVER_NVMCTRL_U2409_H */

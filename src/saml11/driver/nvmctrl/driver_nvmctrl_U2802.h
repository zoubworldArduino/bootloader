/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_nvmctrl_U2802.h
 * \brief ATSAML11 NVMCTRL flash driver (IP NVMCTRL, Microchip module U2802).
 *
 * Driver layer (A): elementary self-programming flash ops backing hal_flash_*.
 * U2802 is functionally close to the SAMD20 U2207 (CTRLA.CMD with ER/WP/PBC,
 * CTRLB.MANW/RWS, INTFLAG.READY, half-word ADDR) but its CMSIS device header is
 * FLAT (plain uint registers, no .reg/.bit union), so it has its own driver that
 * uses the flat accessors in saml11_regs.h. Page 64 B (write), row 256 B (erase).
 */
#ifndef DRIVER_NVMCTRL_U2802_H
#define DRIVER_NVMCTRL_U2802_H

#include "bl_types.h"

#define NVMCTRL_U2802_PAGE_SIZE   64u
#define NVMCTRL_U2802_ROW_SIZE    256u

/** Enable manual write and set conservative wait states. */
void        nvmctrl_u2802_init(void);
/** Erase every row overlapping [addr, addr+len). */
bl_status_t nvmctrl_u2802_erase_row(uint32_t addr, uint32_t len);
/** Program \p len bytes (page-aligned, multiple of 4) from \p data at \p addr. */
bl_status_t nvmctrl_u2802_write_page(uint32_t addr, const uint8_t *data, uint32_t len);
/** Read back from memory-mapped flash. */
bl_status_t nvmctrl_u2802_read(uint32_t addr, uint8_t *data, uint32_t len);

#endif /* DRIVER_NVMCTRL_U2802_H */

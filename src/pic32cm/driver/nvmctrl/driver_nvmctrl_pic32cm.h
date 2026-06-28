/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_nvmctrl_pic32cm.h
 * \brief PIC32CM NVMCTRL flash driver (SAM-classic NVMCTRL, module families
 *        U2207 on the M0+ MC and U2802 on the M23 LS — algorithmically identical),
 *        FLAT register style.
 *
 * Driver layer (A): elementary self-programming flash ops backing hal_flash_*.
 * Like the SAMD20 U2207 and SAML11 U2802: the command lives in CTRLA (CMD[6:0] |
 * CMDEX key 0xA5), ADDR is a HALF-WORD flash address (byte address / 2), the erase
 * unit is a 256 B ROW (4 pages) and write granularity is a 64 B page (manual write
 * mode). Completion is signalled by INTFLAG.READY. Registers are accessed flat from
 * pic32cm_*_regs.h (no .reg/.bit union) since the PIC32CM DFP was unavailable.
 */
#ifndef DRIVER_NVMCTRL_PIC32CM_H
#define DRIVER_NVMCTRL_PIC32CM_H

#include "bl_types.h"

#define NVMCTRL_PIC32CM_PAGE_SIZE   64u    /**< write granularity (page buffer)  */
#define NVMCTRL_PIC32CM_ROW_SIZE    256u   /**< erase granularity (4-page row)   */

/** Manual write mode + 1 wait state (safe for the reset/OSC core frequency). */
void        nvmctrl_pic32cm_init(void);
/** Erase every 256 B row overlapping [addr, addr+len). */
bl_status_t nvmctrl_pic32cm_erase_row(uint32_t addr, uint32_t len);
/** Program \p len bytes (page-aligned, multiple of 4) from \p data at \p addr. */
bl_status_t nvmctrl_pic32cm_write_page(uint32_t addr, const uint8_t *data, uint32_t len);
/** Read back from memory-mapped flash. */
bl_status_t nvmctrl_pic32cm_read(uint32_t addr, uint8_t *data, uint32_t len);

#endif /* DRIVER_NVMCTRL_PIC32CM_H */

/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_nvmctrl_pic32cx.h
 * \brief PIC32CX-SG NVMCTRL flash driver (SAME54-generation NVMCTRL, module family
 *        U2409), FLAT register style.
 *
 * Driver layer (A): elementary self-programming flash ops backing hal_flash_*.
 * Like the SAME54 U2409 (and unlike the SAMD20/PIC32CM U2207/U2802): the command
 * lives in CTRLB (not CTRLA), ADDR is a full byte address (not >>1), the erase unit
 * is an 8 KB BLOCK, and completion is signalled by STATUS.READY + INTFLAG.DONE.
 * Write granularity is a 512 B page (manual mode). Registers are accessed flat from
 * pic32cx_sg_regs.h (no .reg/.bit union). Offsets/CMD/sizes are REAL from the DFP.
 */
#ifndef DRIVER_NVMCTRL_PIC32CX_H
#define DRIVER_NVMCTRL_PIC32CX_H

#include "bl_types.h"

#define NVMCTRL_PIC32CX_PAGE_SIZE   512u    /**< write granularity (page buffer)  */
#define NVMCTRL_PIC32CX_BLOCK_SIZE  8192u   /**< erase granularity (16-page block) */

/** Enable automatic wait states; keep manual write mode (page buffer filled). */
void        nvmctrl_pic32cx_init(void);
/** Erase every 8 KB block overlapping [addr, addr+len). */
bl_status_t nvmctrl_pic32cx_erase_block(uint32_t addr, uint32_t len);
/** Program \p len bytes (page-aligned, multiple of 4) from \p data at \p addr. */
bl_status_t nvmctrl_pic32cx_write_page(uint32_t addr, const uint8_t *data, uint32_t len);
/** Read back from memory-mapped flash. */
bl_status_t nvmctrl_pic32cx_read(uint32_t addr, uint8_t *data, uint32_t len);

#endif /* DRIVER_NVMCTRL_PIC32CX_H */

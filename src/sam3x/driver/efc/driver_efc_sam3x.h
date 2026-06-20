/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_efc_sam3x.h
 * \brief SAM3X8E Enhanced Embedded Flash Controller (EEFC). Page = IFLASH0_PAGE_SIZE.
 *        Erase is implicit in the Erase-Write-Page command, so hal_flash_erase is a
 *        no-op; write programs whole pages. Reads are memory-mapped.
 */
#ifndef DRIVER_EFC_SAM3X_H
#define DRIVER_EFC_SAM3X_H

#include "bl_types.h"

void        efc_sam3x_init(void);
bl_status_t efc_sam3x_erase(uint32_t addr, uint32_t len);    /* no-op (EWP erases) */
bl_status_t efc_sam3x_write(uint32_t addr, const uint8_t *data, uint32_t len);
bl_status_t efc_sam3x_read (uint32_t addr, uint8_t *data, uint32_t len);

#endif /* DRIVER_EFC_SAM3X_H */

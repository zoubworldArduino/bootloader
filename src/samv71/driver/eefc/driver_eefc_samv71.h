/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_eefc_samv71.h
 * \brief SAMV71 Enhanced Embedded Flash Controller (EEFC). Single controller,
 *        512-byte pages, flash mapped at 0x00400000. Same command interface as the
 *        SAM3X EEFC (FKEY/FARG/FCMD via EEFC_FCR, FRDY in EEFC_FSR) but one instance
 *        and a larger page; erase is folded into the Erase-Write-Page command, so
 *        hal_flash_erase is a no-op and write programs whole pages.
 */
#ifndef DRIVER_EEFC_SAMV71_H
#define DRIVER_EEFC_SAMV71_H

#include "bl_types.h"

void        eefc_samv71_init(void);
bl_status_t eefc_samv71_erase(uint32_t addr, uint32_t len);    /* no-op (EWP erases) */
bl_status_t eefc_samv71_write(uint32_t addr, const uint8_t *data, uint32_t len);
bl_status_t eefc_samv71_read (uint32_t addr, uint8_t *data, uint32_t len);

#endif /* DRIVER_EEFC_SAMV71_H */

/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_flash_ftfe.h
 * \brief NXP Kinetis FTFE flash controller driver (program-flash self-programming).
 *
 * Driver layer (A): elementary ops backing hal_flash_*. The FTFE is commanded via
 * the FCCOB register file (command + 24-bit address, then data), launched by
 * clearing FSTAT.CCIF. Erase granularity = 4 KB sector; program granularity = an
 * 8-byte "phrase". The launch+poll critical section runs FROM RAM because, while a
 * program/erase is in flight, the whole program-flash block is unreadable and the
 * bootloader shares block 0 with the application region it writes.
 */
#ifndef DRIVER_FLASH_FTFE_H
#define DRIVER_FLASH_FTFE_H

#include "bl_types.h"

#define FTFE_PHRASE_SIZE   8u      /**< program granularity (Program Phrase)  */
#define FTFE_SECTOR_SIZE   4096u   /**< erase granularity (sector)            */

void        ftfe_init(void);
bl_status_t ftfe_erase_sector(uint32_t addr, uint32_t len);
bl_status_t ftfe_program(uint32_t addr, const uint8_t *data, uint32_t len);
bl_status_t ftfe_read(uint32_t addr, uint8_t *data, uint32_t len);

#endif /* DRIVER_FLASH_FTFE_H */

/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_flash_spm_far.c
 * \brief ATmega2560 SPM flash with FAR addressing (256 KB > 64 KB). Same avr_flash_*
 *        contract as the ATmega328P driver; sets RAMPZ for the high address bits so
 *        SPM/LPM reach the whole flash. Reuses driver_flash_spm.h.
 */
#include "mcu.h"
#include <avr/boot.h>
#include <avr/pgmspace.h>
#include "driver_flash_spm.h"

void avr_flash_init(void) { }

bl_status_t avr_flash_erase(uint32_t addr, uint32_t len)
{
    for (uint32_t a = addr & ~((uint32_t)SPM_PAGESIZE - 1u); a < addr + len; a += SPM_PAGESIZE) {
        RAMPZ = (uint8_t)((a >> 16) & 0xFF);
        boot_page_erase((uint16_t)a);
        boot_spm_busy_wait();
    }
    boot_rww_enable();
    return BL_OK;
}

bl_status_t avr_flash_write(uint32_t addr, const uint8_t *data, uint32_t len)
{
    for (uint32_t off = 0; off < len; off += SPM_PAGESIZE) {
        uint32_t page = addr + off;
        RAMPZ = (uint8_t)((page >> 16) & 0xFF);          /* page-aligned → constant within page */
        boot_page_erase((uint16_t)page);
        boot_spm_busy_wait();
        for (uint16_t i = 0; i < SPM_PAGESIZE; i += 2) {
            uint16_t w = 0xFFFF;
            if (off + i + 1 < len)   w = (uint16_t)(data[off + i] | (data[off + i + 1] << 8));
            else if (off + i < len)  w = (uint16_t)(data[off + i] | 0xFF00);
            boot_page_fill((uint16_t)(page + i), w);
        }
        boot_page_write((uint16_t)page);
        boot_spm_busy_wait();
    }
    boot_rww_enable();
    return BL_OK;
}

bl_status_t avr_flash_read(uint32_t addr, uint8_t *data, uint32_t len)
{
    for (uint32_t i = 0; i < len; i++)
        data[i] = pgm_read_byte_far(addr + i);           /* far read (uses RAMPZ) */
    return BL_OK;
}

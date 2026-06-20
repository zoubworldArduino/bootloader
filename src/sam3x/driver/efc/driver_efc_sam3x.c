/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_efc_sam3x.c
 * \brief SAM3X8E EEFC programming. Fill the page latch via memory-mapped 32-bit
 *        writes, then issue Erase-Write-Page (FCMD=0x03) with the page number.
 *        Sequence follows the SAM datasheet / Atmel libsam efc.c (see CREDITS.md).
 */
#include "mcu.h"
#include "driver_efc_sam3x.h"

#define EFC_FKEY        0x5Au
#define EFC_FCMD_EWP    0x03u    /* erase and write page */

void efc_sam3x_init(void)
{
    EFC0->EEFC_FMR = EEFC_FMR_FWS(4);    /* wait states for the operating frequency */
}

bl_status_t efc_sam3x_erase(uint32_t addr, uint32_t len)
{
    (void)addr; (void)len;                /* erase happens during write (EWP) */
    return BL_OK;
}

bl_status_t efc_sam3x_write(uint32_t addr, const uint8_t *data, uint32_t len)
{
    if ((addr & 3u) || (len & 3u)) return BL_ERR_PARAM;
    const uint32_t ps = IFLASH0_PAGE_SIZE;

    while (len) {
        uint32_t chunk = (len < ps) ? len : ps;
        volatile uint32_t *dst = (volatile uint32_t *)(uintptr_t)addr;
        const uint8_t *s = data;

        for (uint32_t i = 0; i < chunk; i += 4) {
            *dst++ = (uint32_t)s[0] | ((uint32_t)s[1] << 8)
                   | ((uint32_t)s[2] << 16) | ((uint32_t)s[3] << 24);
            s += 4;
        }
        uint32_t page = (addr - IFLASH0_ADDR) / ps;
        EFC0->EEFC_FCR = EEFC_FCR_FKEY(EFC_FKEY) | EEFC_FCR_FARG(page)
                       | EEFC_FCR_FCMD(EFC_FCMD_EWP);
        while (!(EFC0->EEFC_FSR & EEFC_FSR_FRDY)) { }

        addr += chunk; data += chunk; len -= chunk;
    }
    return BL_OK;
}

bl_status_t efc_sam3x_read(uint32_t addr, uint8_t *data, uint32_t len)
{
    const uint8_t *src = (const uint8_t *)(uintptr_t)addr;    /* flash is memory-mapped */
    for (uint32_t i = 0; i < len; i++) data[i] = src[i];
    return BL_OK;
}

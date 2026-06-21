/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_eefc_samv71.c
 * \brief SAMV71 EEFC programming. Fill the 512-byte page latch via memory-mapped
 *        32-bit writes, then issue Erase-Write-Page (FCMD=0x03) with the page
 *        number. Single EEFC controller (vs the SAM3X dual EFC0/EFC1); flash base
 *        is 0x00400000 and the page is 512 B. Sequence mirrors driver_efc_sam3x.c.
 */
#include "mcu.h"
#include "driver_eefc_samv71.h"

#define EEFC_FCMD_EWP   0x03u    /* erase and write page */

void eefc_samv71_init(void)
{
    EEFC->EEFC_FMR = EEFC_FMR_FWS(6);    /* wait states for the operating frequency */
}

bl_status_t eefc_samv71_erase(uint32_t addr, uint32_t len)
{
    (void)addr; (void)len;                /* erase happens during write (EWP) */
    return BL_OK;
}

bl_status_t eefc_samv71_write(uint32_t addr, const uint8_t *data, uint32_t len)
{
    if ((addr & 3u) || (len & 3u)) return BL_ERR_PARAM;
    const uint32_t ps = IFLASH_PAGE_SIZE;

    while (len) {
        uint32_t chunk = (len < ps) ? len : ps;
        volatile uint32_t *dst = (volatile uint32_t *)(uintptr_t)addr;
        const uint8_t *s = data;

        for (uint32_t i = 0; i < chunk; i += 4) {
            *dst++ = (uint32_t)s[0] | ((uint32_t)s[1] << 8)
                   | ((uint32_t)s[2] << 16) | ((uint32_t)s[3] << 24);
            s += 4;
        }
        uint32_t page = (addr - IFLASH_ADDR) / ps;
        EEFC->EEFC_FCR = EEFC_FCR_FKEY_PASSWD | EEFC_FCR_FARG(page)
                       | EEFC_FCR_FCMD(EEFC_FCMD_EWP);
        while (!(EEFC->EEFC_FSR & EEFC_FSR_FRDY)) { }

        addr += chunk; data += chunk; len -= chunk;
    }
    return BL_OK;
}

bl_status_t eefc_samv71_read(uint32_t addr, uint8_t *data, uint32_t len)
{
    const uint8_t *src = (const uint8_t *)(uintptr_t)addr;    /* flash is memory-mapped */
    for (uint32_t i = 0; i < len; i++) data[i] = src[i];
    return BL_OK;
}

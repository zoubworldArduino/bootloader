/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_flash_nvmctrl_dx.c
 * \brief AVR Dx (AVR32/64/128 DA/DB 48) NVMCTRL program/erase for the avrxmega3 group.
 *
 * Same shape as src/avr_du/driver/flash/driver_flash_nvmctrl_dx.c, exposed under the
 * family API (avrxmega3_flash_*). AVR Dx command codes are FLPER (page erase) / FLWR
 * (page write); status uses FLBUSY/EEBUSY. Page = 512 B (PROGMEM_PAGE_SIZE).
 *
 * >64 KB parts (AVR128) expose only a 32 KB flash window at MAPPED_PROGMEM_START; the
 * mapped section is selected by NVMCTRL.CTRLB.FLMAP. We pin it to SECTION0 so the
 * bootloader and the application (both at the bottom of flash) are always reachable
 * through the window. On <=64 KB parts FLMAP has no effect (whole flash fits).
 */
#include "mcu.h"
#include "driver_flash_avrxmega3.h"

/* Flash-busy status bit: FBUSY on the AVR Dx-48 headers (some headers spell it FLBUSY). */
#ifndef NVMCTRL_FBUSY_bm
#  ifdef NVMCTRL_FLBUSY_bm
#    define NVMCTRL_FBUSY_bm  NVMCTRL_FLBUSY_bm
#  else
#    define NVMCTRL_FBUSY_bm  0x01u
#  endif
#endif

#define MAPPED(addr)   ((volatile uint8_t *)(MAPPED_PROGMEM_START + (uint16_t)(addr)))

/* CCP-protected store to NVMCTRL.CTRLA (command). The key write opens a short window
 * during which the next store must land — keep the two stores adjacent. */
static inline void nvm_cmd(uint8_t cmd)
{
    while (NVMCTRL.STATUS & (NVMCTRL_EEBUSY_bm | NVMCTRL_FBUSY_bm)) { }
    CCP = CCP_SPM_gc;
    NVMCTRL.CTRLA = cmd;
    while (NVMCTRL.STATUS & (NVMCTRL_EEBUSY_bm | NVMCTRL_FBUSY_bm)) { }
}

void avrxmega3_flash_init(void)
{
#ifdef NVMCTRL_FLMAP_gm
    /* Map flash SECTION0 (low 32 KB) into the data-space window. */
    NVMCTRL.CTRLB = (NVMCTRL.CTRLB & ~(uint8_t)NVMCTRL_FLMAP_gm) | NVMCTRL_FLMAP_SECTION0_gc;
#endif
    while (NVMCTRL.STATUS & (NVMCTRL_EEBUSY_bm | NVMCTRL_FBUSY_bm)) { }
}

bl_status_t avrxmega3_flash_erase(uint32_t addr, uint32_t len)
{
    uint32_t a = addr & ~(uint32_t)(PROGMEM_PAGE_SIZE - 1u);
    uint32_t end = addr + len;
    for (; a < end; a += PROGMEM_PAGE_SIZE) {
        *MAPPED(a) = 0xFFu;                     /* point the page address */
        nvm_cmd(NVMCTRL_CMD_FLPER_gc);          /* flash page erase */
    }
    return BL_OK;
}

bl_status_t avrxmega3_flash_write(uint32_t addr, const uint8_t *data, uint32_t len)
{
    while (len) {
        uint16_t page_off = (uint16_t)(addr & (PROGMEM_PAGE_SIZE - 1u));
        uint16_t room = (uint16_t)(PROGMEM_PAGE_SIZE - page_off);
        uint16_t chunk = (len < room) ? (uint16_t)len : room;

        for (uint16_t i = 0; i < chunk; i++)
            *MAPPED(addr + i) = data[i];        /* fill the flash page buffer */
        nvm_cmd(NVMCTRL_CMD_FLWR_gc);           /* write the page buffer to flash */

        addr += chunk; data += chunk; len -= chunk;
    }
    return BL_OK;
}

bl_status_t avrxmega3_flash_read(uint32_t addr, uint8_t *data, uint32_t len)
{
    for (uint32_t i = 0; i < len; i++) data[i] = *MAPPED(addr + i);
    return BL_OK;
}

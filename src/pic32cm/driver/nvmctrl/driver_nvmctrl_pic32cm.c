/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_nvmctrl_pic32cm.c
 * \brief PIC32CM NVMCTRL (SAM-classic, module families U2207/U2802) self-
 *        programming flash operations, FLAT register style. Shared by the PIC32CM
 *        MC (M0+) and LS (M23) ports.
 *
 * Sequence model (manual write mode, MANW=1):
 *   erase: ADDR = row half-word address; CTRLA.CMD = ER | KEY.
 *   write: PBC (clear page buffer); fill the page buffer with 32-bit writes to the
 *          mapped flash; ADDR = page half-word address; CTRLA.CMD = WP | KEY.
 * Every command is confirmed by INTFLAG.READY. ADDR holds the BYTE address / 2.
 */
#include "mcu.h"
#include "driver_nvmctrl_pic32cm.h"

static void nvm_cmd(uint16_t cmd)
{
    NVMCTRL_CTRLA = (uint16_t)((cmd & 0x7Fu) | NVMCTRL_CMDEX_KEY);
    while (!(NVMCTRL_INTFLAG & NVMCTRL_INTFLAG_READY)) { }
    NVMCTRL_INTFLAG = NVMCTRL_INTFLAG_READY;     /* W1C */
}

void nvmctrl_pic32cm_init(void)
{
    /* Manual write + 1 wait state (safe for any reset/OSC core frequency). */
    NVMCTRL_CTRLB = NVMCTRL_CTRLB_MANW | NVMCTRL_CTRLB_RWS(1u);
    while (!(NVMCTRL_INTFLAG & NVMCTRL_INTFLAG_READY)) { }
}

bl_status_t nvmctrl_pic32cm_erase_row(uint32_t addr, uint32_t len)
{
    uint32_t a = addr & ~(NVMCTRL_PIC32CM_ROW_SIZE - 1u);
    uint32_t end = addr + len;
    for (; a < end; a += NVMCTRL_PIC32CM_ROW_SIZE) {
        NVMCTRL_ADDR = a >> 1;            /* byte addr -> half-word addr */
        nvm_cmd(NVMCTRL_CMD_ER);
    }
    return BL_OK;
}

bl_status_t nvmctrl_pic32cm_write_page(uint32_t addr, const uint8_t *data, uint32_t len)
{
    if ((addr & 3u) || (len & 3u)) return BL_ERR_PARAM;

    while (len) {
        uint32_t chunk = (len < NVMCTRL_PIC32CM_PAGE_SIZE) ? len : NVMCTRL_PIC32CM_PAGE_SIZE;
        volatile uint32_t *dst = (volatile uint32_t *)(uintptr_t)addr;
        const uint8_t *s = data;

        nvm_cmd(NVMCTRL_CMD_PBC);                /* clear page buffer */
        for (uint32_t i = 0; i < chunk; i += 4) {
            uint32_t w = (uint32_t)s[0] | ((uint32_t)s[1] << 8)
                       | ((uint32_t)s[2] << 16) | ((uint32_t)s[3] << 24);
            *dst++ = w;
            s += 4;
        }
        NVMCTRL_ADDR = addr >> 1;
        nvm_cmd(NVMCTRL_CMD_WP);                 /* write page */

        addr += chunk; data += chunk; len -= chunk;
    }
    return BL_OK;
}

bl_status_t nvmctrl_pic32cm_read(uint32_t addr, uint8_t *data, uint32_t len)
{
    const uint8_t *src = (const uint8_t *)(uintptr_t)addr;
    for (uint32_t i = 0; i < len; i++) data[i] = src[i];
    return BL_OK;
}

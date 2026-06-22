/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_nvmctrl_U2802.c
 * \brief ATSAML11 NVMCTRL (module U2802) self-programming flash operations,
 *        FLAT register style.
 *
 * NVMCTRL_ADDR is a 16-bit (half-word) flash address, i.e. byte address / 2.
 * With manual write (MANW=1): clear the page buffer, fill it via mapped 32-bit
 * writes, then issue Write Page. Same algorithm as the SAMD20 U2207 driver; the
 * only difference is that registers are accessed flat (NVMCTRL_CTRLA as a plain
 * uint16 macro) instead of via the SAMD `.reg`/`.bit` union.
 */
#include "mcu.h"
#include "driver_nvmctrl_U2802.h"

static void nvm_cmd(uint16_t cmd)
{
    NVMCTRL_CTRLA = (uint16_t)((cmd & 0x7Fu) | NVMCTRL_CMDEX_KEY);
    while (!(NVMCTRL_INTFLAG & NVMCTRL_INTFLAG_READY)) { }
    NVMCTRL_INTFLAG = NVMCTRL_INTFLAG_READY;     /* W1C */
}

void nvmctrl_u2802_init(void)
{
    /* Manual write + 1 wait state (safe for any reset/OSC16M core frequency). */
    NVMCTRL_CTRLB = NVMCTRL_CTRLB_MANW | NVMCTRL_CTRLB_RWS(1u);
    while (!(NVMCTRL_INTFLAG & NVMCTRL_INTFLAG_READY)) { }
}

bl_status_t nvmctrl_u2802_erase_row(uint32_t addr, uint32_t len)
{
    uint32_t a = addr & ~(NVMCTRL_U2802_ROW_SIZE - 1u);
    uint32_t end = addr + len;
    for (; a < end; a += NVMCTRL_U2802_ROW_SIZE) {
        NVMCTRL_ADDR = a >> 1;            /* byte addr -> half-word addr */
        nvm_cmd(NVMCTRL_CMD_ER);
    }
    return BL_OK;
}

bl_status_t nvmctrl_u2802_write_page(uint32_t addr, const uint8_t *data, uint32_t len)
{
    if ((addr & 3u) || (len & 3u)) return BL_ERR_PARAM;

    while (len) {
        uint32_t chunk = (len < NVMCTRL_U2802_PAGE_SIZE) ? len : NVMCTRL_U2802_PAGE_SIZE;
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

bl_status_t nvmctrl_u2802_read(uint32_t addr, uint8_t *data, uint32_t len)
{
    const uint8_t *src = (const uint8_t *)(uintptr_t)addr;
    for (uint32_t i = 0; i < len; i++) data[i] = src[i];
    return BL_OK;
}

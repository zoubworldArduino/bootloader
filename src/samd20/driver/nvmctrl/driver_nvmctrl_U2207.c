/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_nvmctrl_U2207.c
 * \brief ATSAMD20 NVMCTRL self-programming flash operations.
 *
 * NVMCTRL->ADDR is a 16-bit (half-word) flash address, i.e. byte address / 2.
 * With manual write (MANW=1): clear page buffer, fill it via mapped 32-bit writes,
 * then issue Write Page.
 */
#include "samd20j18.h"
#include "driver_nvmctrl_U2207.h"

static void nvm_cmd(uint16_t cmd)
{
    NVMCTRL->CTRLA.reg = (uint16_t)(NVMCTRL_CTRLA_CMD(cmd) | NVMCTRL_CTRLA_CMDEX_KEY);
    while (!NVMCTRL->INTFLAG.bit.READY) { }
    NVMCTRL->INTFLAG.reg = NVMCTRL_INTFLAG_READY;
}

void nvmctrl_u2207_init(void)
{
    NVMCTRL->CTRLB.bit.MANW = 1;        /* manual write */
    NVMCTRL->CTRLB.bit.RWS  = 1;        /* 1 wait state: safe for any core freq */
    while (!NVMCTRL->INTFLAG.bit.READY) { }
}

bl_status_t nvmctrl_u2207_erase_row(uint32_t addr, uint32_t len)
{
    uint32_t a = addr & ~(NVMCTRL_U2207_ROW_SIZE - 1u);
    uint32_t end = addr + len;
    for (; a < end; a += NVMCTRL_U2207_ROW_SIZE) {
        NVMCTRL->ADDR.reg = a >> 1;     /* byte addr -> half-word addr */
        nvm_cmd(NVMCTRL_CTRLA_CMD_ER_Val);
    }
    return BL_OK;
}

bl_status_t nvmctrl_u2207_write_page(uint32_t addr, const uint8_t *data, uint32_t len)
{
    if ((addr & 3u) || (len & 3u)) return BL_ERR_PARAM;

    while (len) {
        uint32_t chunk = (len < NVMCTRL_U2207_PAGE_SIZE) ? len : NVMCTRL_U2207_PAGE_SIZE;
        volatile uint32_t *dst = (volatile uint32_t *)(uintptr_t)addr;
        const uint8_t *s = data;

        nvm_cmd(NVMCTRL_CTRLA_CMD_PBC_Val);     /* clear page buffer */
        for (uint32_t i = 0; i < chunk; i += 4) {
            uint32_t w = (uint32_t)s[0] | ((uint32_t)s[1] << 8)
                       | ((uint32_t)s[2] << 16) | ((uint32_t)s[3] << 24);
            *dst++ = w;
            s += 4;
        }
        NVMCTRL->ADDR.reg = addr >> 1;
        nvm_cmd(NVMCTRL_CTRLA_CMD_WP_Val);      /* write page */

        addr += chunk; data += chunk; len -= chunk;
    }
    return BL_OK;
}

bl_status_t nvmctrl_u2207_read(uint32_t addr, uint8_t *data, uint32_t len)
{
    const uint8_t *src = (const uint8_t *)(uintptr_t)addr;
    for (uint32_t i = 0; i < len; i++) data[i] = src[i];
    return BL_OK;
}

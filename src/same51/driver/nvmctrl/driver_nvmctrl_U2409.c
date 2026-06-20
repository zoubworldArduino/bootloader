/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_nvmctrl_U2409.c
 * \brief SAMD51/SAME51 NVMCTRL self-programming flash operations.
 *
 * Sequence model (manual write mode = CTRLA.WMODE reset default):
 *   erase: ADDR = block byte address; CTRLB.CMD = EB | KEY.
 *   write: PBC (clear page buffer); fill the page buffer with 32-bit writes to the
 *          mapped flash; ADDR = page byte address; CTRLB.CMD = WP | KEY.
 * Every command is gated by STATUS.READY and confirmed by INTFLAG.DONE. ADDR holds
 * the byte address directly (the SAMD20 U2207 used a half-word address instead).
 */
#include "mcu.h"
#include "driver_nvmctrl_U2409.h"

static void nvm_cmd(uint16_t cmd_with_key)
{
    while (!(NVMCTRL->STATUS.reg & NVMCTRL_STATUS_READY)) { }
    NVMCTRL->INTFLAG.reg = NVMCTRL_INTFLAG_DONE;        /* clear stale completion */
    NVMCTRL->CTRLB.reg = cmd_with_key;
    while (!(NVMCTRL->INTFLAG.reg & NVMCTRL_INTFLAG_DONE)) { }
}

void nvmctrl_u2409_init(void)
{
    /* Auto wait states: safe at the 48 MHz DFLL reset clock and above. WMODE stays
     * at its MAN (manual) reset value so the page buffer is filled explicitly. */
    NVMCTRL->CTRLA.reg = (NVMCTRL->CTRLA.reg & ~NVMCTRL_CTRLA_WMODE_Msk)
                       | NVMCTRL_CTRLA_AUTOWS | NVMCTRL_CTRLA_WMODE_MAN;
    while (!(NVMCTRL->STATUS.reg & NVMCTRL_STATUS_READY)) { }
}

bl_status_t nvmctrl_u2409_erase_block(uint32_t addr, uint32_t len)
{
    uint32_t a = addr & ~(NVMCTRL_U2409_BLOCK_SIZE - 1u);
    uint32_t end = addr + len;
    for (; a < end; a += NVMCTRL_U2409_BLOCK_SIZE) {
        NVMCTRL->ADDR.reg = a;                          /* byte address */
        nvm_cmd(NVMCTRL_CTRLB_CMD_EB | NVMCTRL_CTRLB_CMDEX_KEY);
    }
    return BL_OK;
}

bl_status_t nvmctrl_u2409_write_page(uint32_t addr, const uint8_t *data, uint32_t len)
{
    if ((addr & 3u) || (len & 3u)) return BL_ERR_PARAM;

    while (len) {
        uint32_t page_off = addr & (NVMCTRL_U2409_PAGE_SIZE - 1u);
        uint32_t room = NVMCTRL_U2409_PAGE_SIZE - page_off;
        uint32_t chunk = (len < room) ? len : room;
        volatile uint32_t *dst = (volatile uint32_t *)(uintptr_t)addr;
        const uint8_t *s = data;

        nvm_cmd(NVMCTRL_CTRLB_CMD_PBC | NVMCTRL_CTRLB_CMDEX_KEY);   /* clear buffer */
        for (uint32_t i = 0; i < chunk; i += 4) {
            uint32_t w = (uint32_t)s[0] | ((uint32_t)s[1] << 8)
                       | ((uint32_t)s[2] << 16) | ((uint32_t)s[3] << 24);
            *dst++ = w;
            s += 4;
        }
        NVMCTRL->ADDR.reg = addr;
        nvm_cmd(NVMCTRL_CTRLB_CMD_WP | NVMCTRL_CTRLB_CMDEX_KEY);    /* write page */

        addr += chunk; data += chunk; len -= chunk;
    }
    return BL_OK;
}

bl_status_t nvmctrl_u2409_read(uint32_t addr, uint8_t *data, uint32_t len)
{
    const uint8_t *src = (const uint8_t *)(uintptr_t)addr;
    for (uint32_t i = 0; i < len; i++) data[i] = src[i];
    return BL_OK;
}

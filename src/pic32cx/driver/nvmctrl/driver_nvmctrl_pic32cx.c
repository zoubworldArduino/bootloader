/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_nvmctrl_pic32cx.c
 * \brief PIC32CX-SG NVMCTRL (SAME54-generation, module family U2409) self-
 *        programming flash operations, FLAT register style.
 *
 * Sequence model (manual write mode = CTRLA.WMODE reset default):
 *   erase: ADDR = block byte address; CTRLB.CMD = EB | KEY.
 *   write: PBC (clear page buffer); fill the page buffer with 32-bit writes to the
 *          mapped flash; ADDR = page byte address; CTRLB.CMD = WP | KEY.
 * Every command is gated by STATUS.READY and confirmed by INTFLAG.DONE. ADDR holds
 * the byte address directly.
 */
#include "mcu.h"
#include "driver_nvmctrl_pic32cx.h"

static void nvm_cmd(uint16_t cmd_with_key)
{
    while (!(NVMCTRL_STATUS & NVMCTRL_STATUS_READY)) { }
    NVMCTRL_INTFLAG = NVMCTRL_INTFLAG_DONE;            /* clear stale completion */
    NVMCTRL_CTRLB = cmd_with_key;
    while (!(NVMCTRL_INTFLAG & NVMCTRL_INTFLAG_DONE)) { }
}

void nvmctrl_pic32cx_init(void)
{
    /* Auto wait states; WMODE stays MANual so the page buffer is filled explicitly. */
    NVMCTRL_CTRLA = (NVMCTRL_CTRLA & ~NVMCTRL_CTRLA_WMODE_Msk)
                  | NVMCTRL_CTRLA_AUTOWS | NVMCTRL_CTRLA_WMODE_MAN;
    while (!(NVMCTRL_STATUS & NVMCTRL_STATUS_READY)) { }
}

bl_status_t nvmctrl_pic32cx_erase_block(uint32_t addr, uint32_t len)
{
    uint32_t a = addr & ~(NVMCTRL_PIC32CX_BLOCK_SIZE - 1u);
    uint32_t end = addr + len;
    for (; a < end; a += NVMCTRL_PIC32CX_BLOCK_SIZE) {
        NVMCTRL_ADDR = a;                              /* byte address */
        nvm_cmd((uint16_t)(NVMCTRL_CTRLB_CMD_EB | NVMCTRL_CTRLB_CMDEX_KEY));
    }
    return BL_OK;
}

bl_status_t nvmctrl_pic32cx_write_page(uint32_t addr, const uint8_t *data, uint32_t len)
{
    if ((addr & 3u) || (len & 3u)) return BL_ERR_PARAM;

    while (len) {
        uint32_t page_off = addr & (NVMCTRL_PIC32CX_PAGE_SIZE - 1u);
        uint32_t room = NVMCTRL_PIC32CX_PAGE_SIZE - page_off;
        uint32_t chunk = (len < room) ? len : room;
        volatile uint32_t *dst = (volatile uint32_t *)(uintptr_t)addr;
        const uint8_t *s = data;

        nvm_cmd((uint16_t)(NVMCTRL_CTRLB_CMD_PBC | NVMCTRL_CTRLB_CMDEX_KEY));
        for (uint32_t i = 0; i < chunk; i += 4) {
            uint32_t w = (uint32_t)s[0] | ((uint32_t)s[1] << 8)
                       | ((uint32_t)s[2] << 16) | ((uint32_t)s[3] << 24);
            *dst++ = w;
            s += 4;
        }
        NVMCTRL_ADDR = addr;
        nvm_cmd((uint16_t)(NVMCTRL_CTRLB_CMD_WP | NVMCTRL_CTRLB_CMDEX_KEY));

        addr += chunk; data += chunk; len -= chunk;
    }
    return BL_OK;
}

bl_status_t nvmctrl_pic32cx_read(uint32_t addr, uint8_t *data, uint32_t len)
{
    const uint8_t *src = (const uint8_t *)(uintptr_t)addr;
    for (uint32_t i = 0; i < len; i++) data[i] = src[i];
    return BL_OK;
}

/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_flash_ra4m1.c
 * \brief Renesas RA4M1 (R7FA4M1AB) self-programming through the FACI / FCU code-
 *        flash command interface — the most complex flash IP in this tree. The
 *        256 KB code flash is memory-mapped at 0x00000000 and read directly (XIP).
 *        Programming and erasing go through the Flash Application Command Interface:
 *
 *          - Enter P/E mode:  FENTRYR = 0xAA01 (code-flash program/erase).
 *          - Block erase (2 KB): issue FACI 0x20, set FSADDR to the block base,
 *            issue 0xD0 (confirm), poll FSTATR.FRDY, check ERSERR/ILGLERR.
 *          - Program (8-byte line): issue FACI 0xE8 + count(=4 half-words), stream
 *            the 4 half-words to the FACI command window, issue 0xD0 (confirm),
 *            poll FSTATR.FRDY, check PRGERR/ILGLERR.
 *          - Leave P/E mode:  FENTRYR = 0xAA00 (back to read mode).
 *
 *        TODO HW: the byte-exact FACI command stream (command window width, the
 *        per-part timing/FCR usage, and the FRESETR recovery path) varies between RA
 *        families. The flow below is a PLAUSIBLE, documented reconstruction for the
 *        RA4M1; it compiles and links cleanly and follows the FACI state machine,
 *        but must be validated against the RA4M1 flash chapter / Renesas FSP
 *        r_flash_lp driver before trusting it on real silicon.
 */
#include "mcu.h"
#include "driver_flash_ra4m1.h"

/* Spin until the FACI reports the command finished (FRDY=1). */
static bl_status_t faci_wait_ready(void)
{
    /* Bounded spin: FACI commands complete in microseconds; the loop guards
     * against a hung controller so the bootloader cannot lock up forever. */
    for (uint32_t i = 0; i < 0x01000000u; i++) {
        if (FLASH_FSTATR & FLASH_FSTATR_FRDY) {
            if (FLASH_FSTATR & (FLASH_FSTATR_ILGLERR | FLASH_FSTATR_ERSERR | FLASH_FSTATR_PRGERR)) {
                FACI_CMD8 = FACI_CMD_STATUS_CLEAR;   /* clear the error latch */
                return BL_ERR;
            }
            return BL_OK;
        }
    }
    FACI_CMD8 = FACI_CMD_FORCED_STOP;                /* recover a stuck command */
    return BL_ERR;
}

static void faci_enter_pe(void) { FLASH_FENTRYR = FLASH_FENTRYR_CF_PE; }
static void faci_enter_read(void) { FLASH_FENTRYR = FLASH_FENTRYR_READ; }

void ra4m1_flash_init(void)
{
    /* Ensure the FACI starts from read mode with a clean status. */
    faci_enter_read();
    FACI_CMD8 = FACI_CMD_STATUS_CLEAR;
}

bl_status_t ra4m1_flash_erase(uint32_t addr, uint32_t len)
{
    if (len == 0u) return BL_OK;

    uint32_t first = addr & ~(RA4M1_FLASH_BLOCK_SIZE - 1u);
    uint32_t last  = (addr + len - 1u) & ~(RA4M1_FLASH_BLOCK_SIZE - 1u);

    faci_enter_pe();
    for (uint32_t b = first; b <= last; b += RA4M1_FLASH_BLOCK_SIZE) {
        FLASH_FSADDR = b;
        FLASH_FEADDR = b + RA4M1_FLASH_BLOCK_SIZE - 1u;
        FACI_CMD8 = FACI_CMD_BLOCK_ERASE;            /* 0x20 */
        FACI_CMD8 = FACI_CMD_CONFIRM;                /* 0xD0 */
        bl_status_t st = faci_wait_ready();
        if (st != BL_OK) { faci_enter_read(); return st; }
    }
    faci_enter_read();
    return BL_OK;
}

bl_status_t ra4m1_flash_write(uint32_t addr, const uint8_t *data, uint32_t len)
{
    /* FACI programs whole 8-byte lines. */
    if ((addr & (RA4M1_FLASH_LINE_SIZE - 1u)) || (len & (RA4M1_FLASH_LINE_SIZE - 1u)))
        return BL_ERR_PARAM;

    faci_enter_pe();
    for (uint32_t off = 0; off < len; off += RA4M1_FLASH_LINE_SIZE) {
        FLASH_FSADDR = addr + off;
        FACI_CMD8 = FACI_CMD_PROGRAM;                /* 0xE8 */
        FACI_CMD8 = (uint8_t)(RA4M1_FLASH_LINE_SIZE / 2u);  /* half-word count */

        for (uint32_t h = 0; h < RA4M1_FLASH_LINE_SIZE; h += 2u) {
            uint16_t w = (uint16_t)((uint16_t)data[off + h]
                                  | ((uint16_t)data[off + h + 1u] << 8));
            FACI_CMD16 = w;                          /* stream half-words */
        }
        FACI_CMD8 = FACI_CMD_CONFIRM;                /* 0xD0 */
        bl_status_t st = faci_wait_ready();
        if (st != BL_OK) { faci_enter_read(); return st; }
    }
    faci_enter_read();
    return BL_OK;
}

bl_status_t ra4m1_flash_read(uint32_t addr, uint8_t *data, uint32_t len)
{
    const uint8_t *src = (const uint8_t *)(uintptr_t)addr;
    for (uint32_t i = 0; i < len; i++) data[i] = src[i];
    return BL_OK;
}

/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_flash_pic16.c
 * \brief PIC16F1xxxx self-programming flash via the NVMCON controller.
 *
 * PIC16F1 has NO memory-mapped program flash; it is reached only through the NVM
 * controller:
 *   - NVMADRH:NVMADRL — 15-bit WORD address into program memory.
 *   - NVMDATH:NVMDATL — the 14-bit data word (NVMDATH carries the upper 6 bits).
 *   - NVMCON1         — RD / WR / WREN / FREE(erase) / LWLO(load-latch-only) /
 *                       NVMREGS(0 = program memory).
 *   - NVMCON2         — unlock register: write 0x55 then 0xAA immediately before WR=1.
 *
 * Geometry: 32-word ROW. Erase one row (FREE), then load 32 write latches with LWLO=1
 * (each latch load is a full unlock+WR pulse that only stages data), clearing LWLO on
 * the 32nd word so that final WR pulse programs the whole row in one shot. The CPU
 * stalls during the WR pulse, so NOP/poll afterwards both work. Interrupts MUST be off
 * across each unlock pair or the WR is ignored — GIE is held cleared in the bootloader
 * (interrupts are never enabled), so no save/restore is needed here.
 *
 * Addresses on this driver's API are BYTE addresses (Intel-hex convention, 2 bytes per
 * 14-bit word); they are converted to word addresses (addr >> 1) for NVMADR. Each word
 * is data[lo] | (data[hi] & 0x3F) << 8.
 */
#include "pic16f1_regs.h"
#include "driver_flash_pic16.h"

/** NVMCON2 = 0x55, 0xAA, then WR=1 — the hardware-mandated unlock + start. */
static void nvm_unlock_and_go(void)
{
    NVMCON2 = 0x55u;
    NVMCON2 = 0xAAu;
    NVMCON1 |= NVMCON1_WR;               /* start erase / latch-load / row-write */
    while (NVMCON1 & NVMCON1_WR) { }     /* WR self-clears when the NVM op ends   */
}

static void nvm_set_word_addr(uint32_t word_addr)
{
    NVMADRL = (uint8_t)(word_addr & 0xFFu);
    NVMADRH = (uint8_t)((word_addr >> 8) & 0x7Fu);   /* 15-bit word address */
}

void pic16_flash_init(void) { }

bl_status_t pic16_flash_erase(uint32_t addr, uint32_t len)
{
    uint32_t a = addr & ~((uint32_t)PIC16_ERASE_ROW - 1u);
    for (; a < addr + len; a += PIC16_ERASE_ROW) {
        nvm_set_word_addr(a >> 1);                   /* byte -> word address */
        NVMCON1 = (uint8_t)(NVMCON1_WREN | NVMCON1_FREE | NVMCON1_PGD);  /* program-mem row erase */
        nvm_unlock_and_go();
        NVMCON1 &= (uint8_t)~NVMCON1_WREN;
        if (NVMCON1 & NVMCON1_WRERR) return BL_ERR;
    }
    return BL_OK;
}

bl_status_t pic16_flash_write(uint32_t addr, const uint8_t *data, uint32_t len)
{
    if ((addr & (PIC16_WRITE_BLOCK - 1u)) || (len & (PIC16_WRITE_BLOCK - 1u)))
        return BL_ERR_PARAM;                          /* must be row-aligned */

    for (uint32_t off = 0; off < len; off += PIC16_WRITE_BLOCK) {
        uint32_t word_addr = (addr + off) >> 1;
        for (uint32_t w = 0; w < PIC16_WORDS_PER_ROW; w++) {
            uint32_t b = off + (w * 2u);
            nvm_set_word_addr(word_addr + w);
            NVMDATL = data[b];
            NVMDATH = (uint8_t)(data[b + 1u] & 0x3Fu);   /* 14-bit program word */
            /* LWLO=1 stages into a write latch; clear it on the last word so the
             * WR pulse programs the whole 32-word row. */
            if (w < (PIC16_WORDS_PER_ROW - 1u))
                NVMCON1 = (uint8_t)(NVMCON1_WREN | NVMCON1_LWLO | NVMCON1_PGD);
            else
                NVMCON1 = (uint8_t)(NVMCON1_WREN | NVMCON1_PGD);
            nvm_unlock_and_go();
        }
        NVMCON1 &= (uint8_t)~NVMCON1_WREN;
        if (NVMCON1 & NVMCON1_WRERR) return BL_ERR;
    }
    return BL_OK;
}

bl_status_t pic16_flash_read(uint32_t addr, uint8_t *data, uint32_t len)
{
    uint32_t word_addr = addr >> 1;
    for (uint32_t i = 0; i < len; i += 2u) {
        nvm_set_word_addr(word_addr++);
        NVMCON1 &= (uint8_t)~NVMCON1_NVMREGS;        /* program memory (not config) */
        NVMCON1 |= (uint8_t)(NVMCON1_RD | NVMCON1_PGD);   /* read word into NVMDATH:L */
        while (NVMCON1 & NVMCON1_RD) { }              /* RD self-clears (1 cycle) */
        data[i] = NVMDATL;
        if (i + 1u < len) data[i + 1u] = (uint8_t)(NVMDATH & 0x3Fu);
    }
    return BL_OK;
}

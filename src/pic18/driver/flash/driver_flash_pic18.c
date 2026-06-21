/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_flash_pic18.c
 * \brief PIC18F46K50 self-programming flash via the table-pointer / EECON engine.
 *        UNVERIFIED (no XC8 toolchain here — see src/pic18/README.md).
 *
 * PIC18 has NO memory-mapped program flash and NO SPM-style instruction. Flash is
 * reached only through:
 *   - TBLPTR (TBLPTRU:H:L) — a 21-bit pointer into program memory.
 *   - TABLAT             — the 8-bit data latch read/written by the table engine.
 *   - TBLRD / TBLWT      — instructions that move a byte between TABLAT and the
 *                          memory at TBLPTR (with optional post-/pre-increment).
 *   - EECON1 / EECON2    — the NVM controller: select flash (EEPGD=1,CFGS=0),
 *                          enable writes (WREN), block-erase (FREE), then the
 *                          mandatory unlock sequence EECON2=0x55, EECON2=0xAA, WR=1.
 *
 * Granularity (PIC18F46K50): erase block = 64 bytes, write block = 64 bytes. A write
 * first loads the 64-byte holding latches with TBLWT*+ (post-increment), then a single
 * EECON1.WR pulse programs the whole block. Interrupts MUST be disabled across the
 * unlock sequence or the WR pulse is ignored by hardware.
 *
 * The TBLRD/TBLWT machine instructions cannot be expressed in portable C. Under XC8
 * they are emitted by the intrinsics __builtin_tblrd()/__builtin_tblwt() or via
 * <xc.h> helpers; here they are represented by the tbl_rd()/tbl_wt_postinc() stubs,
 * marked clearly as XC8-only inline-asm placeholders.
 */
#include "pic18f46k50_regs.h"
#include "driver_flash_pic18.h"

/* ---- table-engine primitives (XC8 inline asm; stubbed without a toolchain) ---- */

static void tbl_set_ptr(uint32_t a)
{
    TBLPTRL = (uint8_t)(a & 0xFFu);
    TBLPTRH = (uint8_t)((a >> 8) & 0xFFu);
    TBLPTRU = (uint8_t)((a >> 16) & 0x1Fu);   /* 21-bit address */
}

/** Read the byte at TBLPTR into TABLAT (TBLRD*). */
static uint8_t tbl_rd(void)
{
#ifdef __XC8
    __asm("TBLRD*");
#endif
    return TABLAT;   /* without XC8 this is a placeholder read */
}

/** Write TABLAT into the holding latch and post-increment TBLPTR (TBLWT*+). */
static void tbl_wt_postinc(uint8_t b)
{
    TABLAT = b;
#ifdef __XC8
    __asm("TBLWT*+");
#endif
}

/** Clear GIE and return its previous state (so we can restore it). */
static uint8_t irq_save(void)
{
    uint8_t g = (uint8_t)(INTCON & INTCON_GIE);
    INTCON &= (uint8_t)~INTCON_GIE;
    return g;
}
static void irq_restore(uint8_t g) { if (g) INTCON |= INTCON_GIE; }

/** EECON2 = 0x55, 0xAA, then WR=1 — the hardware-mandated unlock + start. */
static void nvm_unlock_and_write(void)
{
    uint8_t g = irq_save();
    EECON2 = 0x55u;
    EECON2 = 0xAAu;
    EECON1 |= EECON1_WR;                        /* start erase/write          */
    while (EECON1 & EECON1_WR) { }              /* WR self-clears when done   */
    irq_restore(g);
}

void pic18_flash_init(void) { }

bl_status_t pic18_flash_erase(uint32_t addr, uint32_t len)
{
    uint32_t a = addr & ~((uint32_t)PIC18_ERASE_ROW - 1u);
    for (; a < addr + len; a += PIC18_ERASE_ROW) {
        tbl_set_ptr(a);
        EECON1 = (uint8_t)(EECON1_EEPGD | EECON1_WREN | EECON1_FREE);  /* flash, erase */
        nvm_unlock_and_write();
        EECON1 &= (uint8_t)~EECON1_WREN;
        if (EECON1 & EECON1_WRERR) return BL_ERR;
    }
    return BL_OK;
}

bl_status_t pic18_flash_write(uint32_t addr, const uint8_t *data, uint32_t len)
{
    if ((addr & (PIC18_WRITE_BLOCK - 1u)) || (len & (PIC18_WRITE_BLOCK - 1u)))
        return BL_ERR_PARAM;                   /* must be block-aligned        */

    for (uint32_t off = 0; off < len; off += PIC18_WRITE_BLOCK) {
        tbl_set_ptr(addr + off);
        /* Fill the 64-byte holding latches (TBLWT*+ post-increments TBLPTR). */
        for (uint32_t i = 0; i < PIC18_WRITE_BLOCK; i++)
            tbl_wt_postinc(data[off + i]);
        /* TBLPTR now points just past the block; the WR pulse programs the row
         * the latches belong to (the lower address bits select the block). */
        EECON1 = (uint8_t)(EECON1_EEPGD | EECON1_WREN);   /* flash, write       */
        nvm_unlock_and_write();
        EECON1 &= (uint8_t)~EECON1_WREN;
        if (EECON1 & EECON1_WRERR) return BL_ERR;
    }
    return BL_OK;
}

bl_status_t pic18_flash_read(uint32_t addr, uint8_t *data, uint32_t len)
{
    tbl_set_ptr(addr);
    for (uint32_t i = 0; i < len; i++) {
        data[i] = tbl_rd();
#ifdef __XC8
        __asm("TBLRD*+");                      /* post-increment for next byte */
#else
        tbl_set_ptr(addr + i + 1u);            /* placeholder advance          */
#endif
    }
    return BL_OK;
}

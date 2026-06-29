/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_flash_pic18.c
 * \brief PIC18 self-programming flash — generalized across the classic and the three
 *        modern NVM engines. UNVERIFIED (no PIC18 hardware here — see README.md).
 *
 * One driver, four flash engines (selected by the regs header, mirroring how the
 * PIC16 port generalizes PMCON/EECON/NVMCON in driver_flash_pic16.c):
 *
 *   CLASSIC  (PIC18F45/46K50)      : TBLPTR write-latches + EECON1{EEPGD}/EECON2.
 *   TBL      (K40, K42)            : TBLPTR write-latches + NVMCON1{NVMREG=PFM}/NVMCON2.
 *                                    Same machine as classic, EECON renamed NVMCON and
 *                                    the memory selected by the 2-bit NVMREG field.
 *   NVMCON0  (Q10)                 : word writes via NVMADR/NVMDAT, NVMCON0.NVMEN +
 *                                    NVMCON1 SECER(page erase)/WR(word write), NVMCON2.
 *   NVMCMD   (Q43)                 : command engine — NVMADR/NVMDAT, NVMCON1.NVMCMD,
 *                                    NVMLOCK 0x55/0xAA, NVMCON0.GO (self-clearing).
 *
 * Addresses on this API are BYTE addresses; the bootloader keeps interrupts disabled
 * (GIE held clear) so the 0x55/0xAA unlock pairs are never broken by an ISR.
 */
#include "pic18_regs.h"
#include "driver_flash_pic18.h"

#if !defined(PIC18_NVM_TBL) && !defined(PIC18_NVM_NVMCON0) && \
    !defined(PIC18_NVM_NVMCMD) && !defined(PIC18_NVM_J)
#  define PIC18_NVM_CLASSIC
#endif

/* ============================================================================ *
 *  CLASSIC (PIC18F45/46K50, K22/K80/K90, legacy 65xx/8xxx), TBL (K40/K42) and   *
 *  J-series: all three share the TBLPTR write-latch machine; only the control   *
 *  register (EECON1 vs NVMCON1), the setup-mask bits and the erase/write block   *
 *  geometry differ. The J-series EECON1 has no EEPGD bit (program flash only).   *
 * ============================================================================ */
#if defined(PIC18_NVM_CLASSIC) || defined(PIC18_NVM_TBL) || defined(PIC18_NVM_J)

static void tbl_set_ptr(uint32_t a)
{
    TBLPTRL = (uint8_t)(a & 0xFFu);
    TBLPTRH = (uint8_t)((a >> 8) & 0xFFu);
    TBLPTRU = (uint8_t)((a >> 16) & 0x1Fu);   /* 21-bit program address */
}

static uint8_t tbl_rd(void)
{
#ifdef __XC8
    __asm("TBLRD*");
#endif
    return TABLAT;
}

static void tbl_wt_postinc(uint8_t b)
{
    TABLAT = b;
#ifdef __XC8
    __asm("TBLWT*+");
#endif
}

/* The global-IRQ-enable register is INTCON on classic/K40/Q10 but INTCON0 on the
 * vectored-interrupt parts (K42); the regs header overrides PIC18_GIE_REG there. */
#ifndef PIC18_GIE_REG
#  define PIC18_GIE_REG INTCON
#endif
static uint8_t irq_save(void)
{
    uint8_t g = (uint8_t)(PIC18_GIE_REG & INTCON_GIE);
    PIC18_GIE_REG &= (uint8_t)~INTCON_GIE;
    return g;
}
static void irq_restore(uint8_t g) { if (g) PIC18_GIE_REG |= INTCON_GIE; }

#if defined(PIC18_NVM_CLASSIC)
#  define NVM_CTRL          EECON1
#  define NVM_UNLOCK_REG    EECON2
#  define NVM_ERASE_SETUP   (uint8_t)(EECON1_EEPGD | EECON1_WREN | EECON1_FREE)
#  define NVM_WRITE_SETUP   (uint8_t)(EECON1_EEPGD | EECON1_WREN)
#  define NVM_WREN_BIT      EECON1_WREN
#  define NVM_WR_BIT        EECON1_WR
#  define NVM_WRERR_BIT     EECON1_WRERR
#elif defined(PIC18_NVM_J)   /* J-series: EECON1 without EEPGD/CFGS (program flash only) */
#  define NVM_CTRL          EECON1
#  define NVM_UNLOCK_REG    EECON2
#  define NVM_ERASE_SETUP   (uint8_t)(EECON1_WREN | EECON1_FREE)
#  define NVM_WRITE_SETUP   (uint8_t)(EECON1_WREN)
#  define NVM_WREN_BIT      EECON1_WREN
#  define NVM_WR_BIT        EECON1_WR
#  define NVM_WRERR_BIT     EECON1_WRERR
#else  /* TBL (K40/K42) */
#  define NVM_CTRL          NVMCON1
#  define NVM_UNLOCK_REG    NVMCON2
#  define NVM_ERASE_SETUP   (uint8_t)(NVMCON1_NVMREG_PFM | NVMCON1_WREN | NVMCON1_FREE)
#  define NVM_WRITE_SETUP   (uint8_t)(NVMCON1_NVMREG_PFM | NVMCON1_WREN)
#  define NVM_WREN_BIT      NVMCON1_WREN
#  define NVM_WR_BIT        NVMCON1_WR
#  define NVM_WRERR_BIT     NVMCON1_WRERR
#endif

static void nvm_unlock_and_write(void)
{
    uint8_t g = irq_save();
    NVM_UNLOCK_REG = 0x55u;
    NVM_UNLOCK_REG = 0xAAu;
    NVM_CTRL |= NVM_WR_BIT;                  /* start erase/write          */
    while (NVM_CTRL & NVM_WR_BIT) { }        /* WR self-clears when done   */
    irq_restore(g);
}

void pic18_flash_init(void) { }

bl_status_t pic18_flash_erase(uint32_t addr, uint32_t len)
{
    uint32_t a = addr & ~((uint32_t)PIC18_ERASE_ROW - 1u);
    for (; a < addr + len; a += PIC18_ERASE_ROW) {
        tbl_set_ptr(a);
        NVM_CTRL = NVM_ERASE_SETUP;
        nvm_unlock_and_write();
        NVM_CTRL &= (uint8_t)~NVM_WREN_BIT;
        if (NVM_CTRL & NVM_WRERR_BIT) return BL_ERR;
    }
    return BL_OK;
}

bl_status_t pic18_flash_write(uint32_t addr, const uint8_t *data, uint32_t len)
{
    if ((addr & (PIC18_WRITE_BLOCK - 1u)) || (len & (PIC18_WRITE_BLOCK - 1u)))
        return BL_ERR_PARAM;                /* must be block-aligned */

    for (uint32_t off = 0; off < len; off += PIC18_WRITE_BLOCK) {
        tbl_set_ptr(addr + off);
        for (uint32_t i = 0; i < PIC18_WRITE_BLOCK; i++)
            tbl_wt_postinc(data[off + i]);  /* fill the holding latches */
        NVM_CTRL = NVM_WRITE_SETUP;
        nvm_unlock_and_write();
        NVM_CTRL &= (uint8_t)~NVM_WREN_BIT;
        if (NVM_CTRL & NVM_WRERR_BIT) return BL_ERR;
    }
    return BL_OK;
}

bl_status_t pic18_flash_read(uint32_t addr, uint8_t *data, uint32_t len)
{
    tbl_set_ptr(addr);
    for (uint32_t i = 0; i < len; i++) {
        data[i] = tbl_rd();
#ifdef __XC8
        __asm("TBLRD*+");                   /* post-increment for next byte */
#else
        tbl_set_ptr(addr + i + 1u);
#endif
    }
    return BL_OK;
}

/* ============================================================================ *
 *  NVMCON0 engine (Q10): NVMADR/NVMDAT word write + sector(page) erase         *
 * ============================================================================ */
#elif defined(PIC18_NVM_NVMCON0)

static void nvm_set_addr(uint32_t a)
{
    NVMADRL = (uint8_t)(a & 0xFFu);
    NVMADRH = (uint8_t)((a >> 8) & 0xFFu);
    NVMADRU = (uint8_t)((a >> 16) & 0x3Fu);   /* 22-bit byte address */
}

/* Q10: enable NVM, select the op in NVMCON1, then NVMCON2 0x55/0xAA + go bit. */
static void nvm_unlock_and_go(uint8_t op_bit)
{
    NVMCON0 |= NVMCON0_NVMEN;
    NVMCON1  = op_bit;
    NVMCON2  = 0x55u;
    NVMCON2  = 0xAAu;
    NVMCON1 |= op_bit;                        /* op bit start; self-clears */
    while (NVMCON1 & op_bit) { }
    NVMCON0 &= (uint8_t)~NVMCON0_NVMEN;
}

void pic18_flash_init(void) { }

bl_status_t pic18_flash_erase(uint32_t addr, uint32_t len)
{
    uint32_t a = addr & ~((uint32_t)PIC18_ERASE_ROW - 1u);
    for (; a < addr + len; a += PIC18_ERASE_ROW) {
        nvm_set_addr(a);
        nvm_unlock_and_go(NVMCON1_Q_SECER);  /* sector (page) erase */
        if (NVMCON0 & NVMCON0_NVMERR) return BL_ERR;
    }
    return BL_OK;
}

bl_status_t pic18_flash_write(uint32_t addr, const uint8_t *data, uint32_t len)
{
    if ((addr & (PIC18_WRITE_BLOCK - 1u)) || (len & (PIC18_WRITE_BLOCK - 1u)))
        return BL_ERR_PARAM;

    for (uint32_t i = 0; i < len; i += 2u) {
        nvm_set_addr(addr + i);
        NVMDATL = data[i];
        NVMDATH = (uint8_t)((i + 1u < len) ? data[i + 1u] : 0xFFu);
        nvm_unlock_and_go(NVMCON1_Q_WR);     /* write one 16-bit word */
        if (NVMCON0 & NVMCON0_NVMERR) return BL_ERR;
    }
    return BL_OK;
}

bl_status_t pic18_flash_read(uint32_t addr, uint8_t *data, uint32_t len)
{
    for (uint32_t i = 0; i < len; i += 2u) {
        nvm_set_addr(addr + i);
        NVMCON0 |= NVMCON0_NVMEN;
        NVMCON1  = NVMCON1_Q_RD;
        NVMCON1 |= NVMCON1_Q_RD;             /* RD self-clears */
        while (NVMCON1 & NVMCON1_Q_RD) { }
        NVMCON0 &= (uint8_t)~NVMCON0_NVMEN;
        data[i] = NVMDATL;
        if (i + 1u < len) data[i + 1u] = NVMDATH;
    }
    return BL_OK;
}

/* ============================================================================ *
 *  NVMCMD engine (Q43): NVMADR/NVMDAT + NVMCON1.NVMCMD + NVMLOCK + NVMCON0.GO  *
 * ============================================================================ */
#elif defined(PIC18_NVM_NVMCMD)

static void nvm_set_addr(uint32_t a)
{
    NVMADRL = (uint8_t)(a & 0xFFu);
    NVMADRH = (uint8_t)((a >> 8) & 0xFFu);
    NVMADRU = (uint8_t)((a >> 16) & 0x3Fu);   /* 22-bit byte address */
}

/* Q43: load NVMCMD, NVMLOCK 0x55/0xAA, then NVMCON0.GO=1; GO self-clears. */
static void nvm_cmd_go(uint8_t cmd)
{
    NVMCON1 = cmd;
    NVMLOCK = 0x55u;
    NVMLOCK = 0xAAu;
    NVMCON0 |= NVMCON0_GO;
    while (NVMCON0 & NVMCON0_GO) { }
}

void pic18_flash_init(void) { }

bl_status_t pic18_flash_erase(uint32_t addr, uint32_t len)
{
    uint32_t a = addr & ~((uint32_t)PIC18_ERASE_ROW - 1u);
    for (; a < addr + len; a += PIC18_ERASE_ROW) {
        nvm_set_addr(a);
        nvm_cmd_go(PIC18_NVMCMD_ERASE_PAGE);
        if (NVMCON1 & NVMCON1_WRERRX) return BL_ERR;
    }
    return BL_OK;
}

bl_status_t pic18_flash_write(uint32_t addr, const uint8_t *data, uint32_t len)
{
    if ((addr & (PIC18_WRITE_BLOCK - 1u)) || (len & (PIC18_WRITE_BLOCK - 1u)))
        return BL_ERR_PARAM;

    for (uint32_t i = 0; i < len; i += 2u) {
        nvm_set_addr(addr + i);
        NVMDATL = data[i];
        NVMDATH = (uint8_t)((i + 1u < len) ? data[i + 1u] : 0xFFu);
        nvm_cmd_go(PIC18_NVMCMD_WRITE_WORD);
        if (NVMCON1 & NVMCON1_WRERRX) return BL_ERR;
    }
    return BL_OK;
}

bl_status_t pic18_flash_read(uint32_t addr, uint8_t *data, uint32_t len)
{
    for (uint32_t i = 0; i < len; i += 2u) {
        nvm_set_addr(addr + i);
        nvm_cmd_go(PIC18_NVMCMD_READ);
        data[i] = NVMDATL;
        if (i + 1u < len) data[i + 1u] = NVMDATH;
    }
    return BL_OK;
}

#endif /* engine select */

/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_nvm_dspic33ck.c
 * \brief dsPIC33CK (16-bit DSC) self-program via NVMCON + the NVMKEY unlock sequence.
 *        FLAT NVM model (same as the 33CH master core): NVMADRU:NVMADR select the
 *        target row/page and NVMSRCADR points at the RAM source for a row write. Erase
 *        by *page* (512 instr words), write by *row* (128 instr words).
 *
 * dsPIC flash model:
 *  - Program memory is 24-bit instruction words at even PC addresses; the host .hex
 *    carries each word as 4 bytes (low 16 bits + a phantom byte that reads 0). The
 *    bootloader treats program space as a byte stream of 4-byte words.
 *  - Destination: NVMADRU = upper bits, NVMADR = low 16 of the 24-bit PC. For a row
 *    write, NVMSRCADR points at the RAM buffer holding the row image.
 *  - Every WR is armed by the NVMKEY 0x55/0xAA unlock immediately preceding setting
 *    NVMCON.WR. On a real build the WR set + the two key writes must be a tight,
 *    uninterrupted sequence (XC16: __builtin_write_NVM()). We open-code it and note
 *    the constraint.
 *
 * ⚠️ NOT compile-verified against silicon. Register addresses are from the XC16 device
 * gld (authoritative). Prefer the XC16 NVM intrinsics on a real build.
 */
#include "dspic33ck_regs.h"
#include "config.h"
#include "driver_nvm_dspic33ck.h"

/* One RAM-resident row image (in instruction words, carried as 4 bytes each). */
static uint8_t s_row[DSP_FLASH_ROW_BYTES];

static bl_status_t nvm_exec(uint16_t op)
{
    DSP_NVMCON  = (uint16_t)(DSP_NVMCON_WREN | op);
    /* --- timing-critical unlock: keep these three steps uninterrupted --- */
    DSP_NVMKEY  = 0x55u;
    DSP_NVMKEY  = 0xAAu;
    DSP_NVMCON |= DSP_NVMCON_WR;     /* XC16: __builtin_write_NVM() */
    /* -------------------------------------------------------------------- */
    while (DSP_NVMCON & DSP_NVMCON_WR) { }
    return (DSP_NVMCON & DSP_NVMCON_WRERR) ? BL_ERR_VERIFY : BL_OK;
}

/* Load NVMADRU:NVMADR from a flat byte address (4 bytes per instruction word). */
static void nvm_set_target(uint32_t byte_addr)
{
    uint32_t pc = (byte_addr / DSP_FLASH_BYTES_PER_WORD) * 2u;  /* 2 PC per word */
    DSP_NVMADR  = (uint16_t)(pc & 0xFFFFu);
    DSP_NVMADRU = (uint16_t)((pc >> 16) & 0x00FFu);
}

void nvm_dspic_init(void) { }

bl_status_t nvm_dspic_erase(uint32_t addr, uint32_t len)
{
    uint32_t a = addr & ~((uint32_t)DSP_FLASH_PAGE_BYTES - 1u);
    for (; a < addr + len; a += DSP_FLASH_PAGE_BYTES) {
        nvm_set_target(a);
        bl_status_t st = nvm_exec(DSP_NVMOP_ERPAGE);
        if (st != BL_OK) return st;
    }
    return BL_OK;
}

bl_status_t nvm_dspic_write(uint32_t addr, const uint8_t *data, uint32_t len)
{
    if ((addr % DSP_FLASH_ROW_BYTES) || (len % DSP_FLASH_ROW_BYTES))
        return BL_ERR_PARAM;
    while (len) {
        for (uint32_t i = 0; i < DSP_FLASH_ROW_BYTES; i++) s_row[i] = data[i];
        nvm_set_target(addr);
        DSP_NVMSRCADR = (uint16_t)((uintptr_t)s_row & 0xFFFFu);  /* near RAM */
        bl_status_t st = nvm_exec(DSP_NVMOP_WRROW);
        if (st != BL_OK) return st;
        addr += DSP_FLASH_ROW_BYTES;
        data += DSP_FLASH_ROW_BYTES;
        len  -= DSP_FLASH_ROW_BYTES;
    }
    return BL_OK;
}

/* Program-space read via the table interface (TBLPAG + TBLRDL/H) under XC16. Modeled
 * as a 4-byte word view (low 16 + phantom 0). */
bl_status_t nvm_dspic_read(uint32_t addr, uint8_t *data, uint32_t len)
{
    for (uint32_t i = 0; i < len; i++) data[i] = 0xFFu;   /* TODO: TBLRD via XC16 */
    (void)addr;
    return BL_OK;
}

/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_nvm_dspic33f.c
 * \brief dsPIC33F (FJ, 16-bit DSC) self-program via NVMCON + the TBLWT write latches.
 *        Erase by *page* (512 instr words), program by *row* (64 instr words). The
 *        original dsPIC33F core has NO NVMADR registers: the destination is selected
 *        through the table interface (TBLPAG + table offset) and the row image is
 *        loaded into the volatile latches with TBLWTL/TBLWTH before NVMCON.WR.
 *
 * dsPIC flash model (vs the flat NVMADR/NVMSRCADR 33C/CK/CH variant):
 *  - Program memory is 24-bit instruction words at even PC addresses; the host .hex
 *    carries each word as 4 bytes (low 16 bits + a phantom byte that reads 0). The
 *    bootloader treats program space as a byte stream of 4-byte words.
 *  - For a row program: set TBLPAG to the upper 8 PC bits, then TBLWTL/TBLWTH each of
 *    the 64 instruction words into the latches (low 16 + high phantom byte), then run
 *    the unlock + WR cycle. For a page erase: TBLPAG + a single dummy TBLWTL inside the
 *    target page latches the page address, then WR.
 *  - Every WR is armed by the NVMKEY 0x55/0xAA unlock immediately preceding the WR set.
 *    The XC16 intrinsic __builtin_write_NVM() performs the unlock + WR as the required
 *    tight, uninterruptible sequence; we use it (and the TBLWT intrinsics) here.
 *
 * ⚠️ NOT compile-verified against silicon. The flow mirrors the dsPIC33F FRM; the
 * register *addresses* are taken from the XC16 device gld (authoritative).
 */
#include "dspic33f_regs.h"
#include "config.h"
#include "driver_nvm_dspic33f.h"

/* Run one armed NVM cycle: NVMCON already holds WREN|op. __builtin_write_NVM does the
 * 0x55/0xAA unlock and sets WR; poll WR, then report WRERR. */
static bl_status_t nvm_exec(void)
{
    __builtin_write_NVM();              /* unlock (NVMKEY 0x55,0xAA) + set WR */
    while (DSP_NVMCON & DSP_NVMCON_WR) { }
    return (DSP_NVMCON & DSP_NVMCON_WRERR) ? BL_ERR_VERIFY : BL_OK;
}

/* byte address (4 bytes/instr word) -> 24-bit program counter (2 PC per word). */
static uint32_t byte_to_pc(uint32_t byte_addr)
{
    return (byte_addr / DSP_FLASH_BYTES_PER_WORD) * 2u;
}

void nvm_dspic_init(void) { }

bl_status_t nvm_dspic_erase(uint32_t addr, uint32_t len)
{
    uint32_t a = addr & ~((uint32_t)DSP_FLASH_PAGE_BYTES - 1u);
    for (; a < addr + len; a += DSP_FLASH_PAGE_BYTES) {
        uint32_t pc = byte_to_pc(a);
        DSP_NVMCON = (uint16_t)(DSP_NVMCON_WREN | DSP_NVMOP_ERPAGE);
        DSP_TBLPAG = (uint16_t)((pc >> 16) & 0xFFu);
        __builtin_tblwtl((uint16_t)(pc & 0xFFFFu), 0);   /* latch the page address */
        bl_status_t st = nvm_exec();
        if (st != BL_OK) return st;
    }
    return BL_OK;
}

bl_status_t nvm_dspic_write(uint32_t addr, const uint8_t *data, uint32_t len)
{
    if ((addr % DSP_FLASH_ROW_BYTES) || (len % DSP_FLASH_ROW_BYTES))
        return BL_ERR_PARAM;
    while (len) {
        uint32_t pc = byte_to_pc(addr);
        DSP_NVMCON = (uint16_t)(DSP_NVMCON_WREN | DSP_NVMOP_WRROW);
        DSP_TBLPAG = (uint16_t)((pc >> 16) & 0xFFu);
        for (uint32_t i = 0; i < DSP_FLASH_ROW_INSTR; i++) {
            uint16_t lo = (uint16_t)(data[0] | ((uint16_t)data[1] << 8));
            uint16_t hi = (uint16_t)data[2];               /* phantom byte = data[3] */
            __builtin_tblwtl((uint16_t)((pc + 2u * i) & 0xFFFFu), lo);
            __builtin_tblwth((uint16_t)((pc + 2u * i) & 0xFFFFu), hi);
            data += DSP_FLASH_BYTES_PER_WORD;
        }
        bl_status_t st = nvm_exec();
        if (st != BL_OK) return st;
        addr += DSP_FLASH_ROW_BYTES;
        len  -= DSP_FLASH_ROW_BYTES;
    }
    return BL_OK;
}

/* Program-space read via the table interface (TBLPAG + TBLRDL/H). Modeled as a 4-byte
 * word view (low 16 + phantom 0); real reads use __builtin_tblrdl/h under XC16. */
bl_status_t nvm_dspic_read(uint32_t addr, uint8_t *data, uint32_t len)
{
    for (uint32_t i = 0; i < len; i++) data[i] = 0xFFu;   /* TODO: TBLRD via XC16 */
    (void)addr;
    return BL_OK;
}

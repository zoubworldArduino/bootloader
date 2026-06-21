/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_nvm_dspic33ch.c
 * \brief dsPIC33CH (16-bit DSC) self-program via NVMCON + the NVMKEY unlock sequence.
 *        Erase by *page* (512 instr words), write by *row* (128 instr words sourced
 *        from RAM through NVMSRCADR). UNVERIFIED — no XC16 here (see src/dspic/README).
 *
 * dsPIC flash model (vs AVR SPM / ARM NVMCTRL/FPEC):
 *  - Program memory is 24-bit instruction words at even PC addresses; the host .hex
 *    carries each word as 4 bytes (low 16 bits + a phantom byte that reads 0). The
 *    bootloader treats program space as a byte stream of 4-byte words; the host
 *    uploader must lay images out the same way.
 *  - The target program address is split: NVMADRU = upper bits, NVMADR = low 16 bits
 *    of the 24-bit PC. For a row write, NVMSRCADR points at the RAM buffer holding
 *    the row image (NVMADR/NVMSRCADR flat variant used on dsPIC33CH).
 *  - Every WR must be armed by the unlock: NVMKEY=0x55, NVMKEY=0xAA, then set
 *    NVMCON.WR in the *next* instruction. On a real build, the WR set + the two key
 *    writes must be a tight, uninterrupted sequence (XC16: __builtin_write_NVM() or
 *    the dedicated asm). Here we model it with plain register writes and document
 *    that the timing-critical asm is supplied by XC16 when available.
 *
 * ⚠️ NOT compile-verified. With XC16 installed, prefer the toolchain intrinsics
 * (`__builtin_write_NVM`, `__builtin_tblwtl/h`, `TBLPAG`) which guarantee the
 * single-cycle WR arming this C cannot express portably.
 */
#include "dspic33ch_regs.h"
#include "config.h"
#include "driver_nvm_dspic33ch.h"

/* One RAM-resident row image (in instruction words, carried as 4 bytes each). */
static uint8_t s_row[DSP_FLASH_ROW_BYTES];

/*
 * Arm and run one NVM operation. The NVMKEY 0x55/0xAA sequence must immediately
 * precede setting WR; under XC16 this is `__builtin_write_NVM()`. We open-code it
 * and note the constraint. Poll WR until the cycle completes.
 */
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
    /* Writes are row-aligned, row-sized chunks sourced from a RAM buffer. */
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

/*
 * Program-space read. dsPIC reads flash via the table interface (TBLPAG + TBLRDL/H)
 * or PSV; there is no flat data-space alias of program flash. Under XC16 this is
 * `__builtin_tblpage/__builtin_tbloffset` + `__builtin_tblrdl/h`. We model a 4-byte
 * word view (low 16 bits + phantom 0) and leave the real table-read to XC16.
 */
bl_status_t nvm_dspic_read(uint32_t addr, uint8_t *data, uint32_t len)
{
    for (uint32_t i = 0; i < len; i++) data[i] = 0xFFu;   /* TODO: TBLRD via XC16 */
    (void)addr;
    return BL_OK;
}

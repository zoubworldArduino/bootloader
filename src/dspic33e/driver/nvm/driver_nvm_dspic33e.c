/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_nvm_dspic33e.c
 * \brief dsPIC33E (EP, 16-bit DSC) self-program via NVMCON + NVMADR/NVMADRU destination
 *        and the TBLWT write latches for the row data. Erase by *page* (512 instr
 *        words), program by *row* (128 instr words).
 *
 * dsPIC33E flash model (hybrid of 33F latches and 33C flat addressing):
 *  - Destination is register-selected: NVMADRU:NVMADR = the 24-bit program counter of
 *    the row/page. There is NO NVMSRCADR; the row image is loaded into the volatile
 *    write *latches* with TBLWTL/TBLWTH (TBLPAG = latch page 0xFA) before NVMCON.WR.
 *  - Program memory is 24-bit instruction words at even PC; the host .hex carries each
 *    word as 4 bytes (low 16 + a phantom byte that reads 0). 4-byte word stream view.
 *  - Every WR is armed by the NVMKEY 0x55/0xAA unlock immediately preceding the WR set;
 *    __builtin_write_NVM() performs that tight, uninterruptible sequence.
 *
 * ⚠️ NOT compile-verified against silicon. Flow follows the dsPIC33E FRM; the register
 * addresses are taken from the XC16 device gld (authoritative).
 */
#include "dspic33e_regs.h"
#include "config.h"
#include "driver_nvm_dspic33e.h"

static bl_status_t nvm_exec(void)
{
    __builtin_write_NVM();              /* unlock (NVMKEY 0x55,0xAA) + set WR */
    while (DSP_NVMCON & DSP_NVMCON_WR) { }
    return (DSP_NVMCON & DSP_NVMCON_WRERR) ? BL_ERR_VERIFY : BL_OK;
}

static uint32_t byte_to_pc(uint32_t byte_addr)
{
    return (byte_addr / DSP_FLASH_BYTES_PER_WORD) * 2u;
}

static void nvm_set_target(uint32_t pc)
{
    DSP_NVMADR  = (uint16_t)(pc & 0xFFFFu);
    DSP_NVMADRU = (uint16_t)((pc >> 16) & 0x00FFu);
}

void nvm_dspic_init(void) { }

bl_status_t nvm_dspic_erase(uint32_t addr, uint32_t len)
{
    uint32_t a = addr & ~((uint32_t)DSP_FLASH_PAGE_BYTES - 1u);
    for (; a < addr + len; a += DSP_FLASH_PAGE_BYTES) {
        DSP_NVMCON = (uint16_t)(DSP_NVMCON_WREN | DSP_NVMOP_ERPAGE);
        nvm_set_target(byte_to_pc(a));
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
        nvm_set_target(pc);
        /* Fill the row write latches (latch page 0xFA), offset 0,2,4,... */
        DSP_TBLPAG = (uint16_t)DSP_NVM_LATCH_PAGE;
        for (uint32_t i = 0; i < DSP_FLASH_ROW_INSTR; i++) {
            uint16_t lo = (uint16_t)(data[0] | ((uint16_t)data[1] << 8));
            uint16_t hi = (uint16_t)data[2];               /* phantom byte = data[3] */
            __builtin_tblwtl((uint16_t)(2u * i), lo);
            __builtin_tblwth((uint16_t)(2u * i), hi);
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

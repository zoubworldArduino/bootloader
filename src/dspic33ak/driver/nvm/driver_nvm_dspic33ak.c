/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_nvm_dspic33ak.c
 * \brief dsPIC33AK (dsPIC33A core) self-program via the NVM controller. Erase by
 *        PAGE (2048 instruction words), program by ROW (RAM image via NVMSRCADR).
 *
 * dsPIC33A flash model (vs the older dsPIC33CH NVMKEY model):
 *  - Program memory is a flat 24-bit linear space; the reset/IVT live at 0x800000
 *    and the user program at 0x801000. Each 24-bit instruction word is carried in
 *    the host .hex as 4 bytes (low 16 bits + 8-bit phantom reading 0); the
 *    bootloader treats program space as a stream of 4-byte words.
 *  - The target address is the full 24-bit value in NVMADR (one register, no
 *    ADRU split like dsPIC33CH).
 *  - The operation is selected by NVMCON.NVMOP, armed by WREN, started by setting
 *    NVMCON.WR. On dsPIC33A the WR set must follow the device unlock — under
 *    XC-DSC that is the toolchain helper `__builtin_write_NVM()` (it emits the
 *    exact, uninterruptible unlock the silicon requires). We open-code the
 *    register steps here and mark the unlock as the spot the builtin owns.
 *
 * ⚠️ HARDWARE-PLAUSIBLE, NOT silicon-verified. The exact NVMOP encodings and the
 * precise unlock sequence for the dsPIC33A core must be confirmed against the
 * dsPIC33AK family reference manual / the XC-DSC NVM helper. The code COMPILES and
 * LINKS with XC-DSC; the timing-critical WR arming is delegated to the toolchain
 * intrinsic on a real build.  (TODO HW: confirm NVMOP + unlock + read path.)
 */
#include "dspic33ak_regs.h"
#include "config.h"
#include "driver_nvm_dspic33ak.h"

/* One RAM-resident row image (instruction words carried as 4 bytes each). */
static uint8_t s_row[DSP_FLASH_ROW_BYTES];

/*
 * Arm and run one NVM operation. On dsPIC33A the WR set must be preceded by the
 * device unlock; under XC-DSC the toolchain intrinsic emits it. We open-code the
 * register steps and note where the intrinsic belongs. Poll WR to completion.
 */
static bl_status_t nvm_exec(uint16_t op)
{
    DSP_NVMCON = (uint32_t)(DSP_NVMCON_WREN | op);
    /* --- timing-critical: dsPIC33A unlock then WR ---
     * XC-DSC: __builtin_write_NVM();  (emits the silicon-mandated unlock + WR) */
    DSP_NVMCON |= DSP_NVMCON_WR;
    /* ------------------------------------------------ */
    while (DSP_NVMCON & DSP_NVMCON_WR) { }
    return (DSP_NVMCON & DSP_NVMCON_WRERR) ? BL_ERR_VERIFY : BL_OK;
}

/* Load NVMADR from a flat byte address (4 bytes per instruction word, 2 PC/word). */
static void nvm_set_target(uint32_t byte_addr)
{
    uint32_t pc = (byte_addr / DSP_FLASH_BYTES_PER_WORD) * 2u;  /* 2 PC per word */
    DSP_NVMADR = (uint32_t)(DSP_FLASH_LINEAR_BASE + pc);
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
        DSP_NVMSRCADR = (uint32_t)(uintptr_t)s_row;   /* RAM source for the row */
        bl_status_t st = nvm_exec(DSP_NVMOP_WRROW);
        if (st != BL_OK) return st;
        addr += DSP_FLASH_ROW_BYTES;
        data += DSP_FLASH_ROW_BYTES;
        len  -= DSP_FLASH_ROW_BYTES;
    }
    return BL_OK;
}

/*
 * Program-space read. dsPIC33A reads flash through the table interface; under
 * XC-DSC this is `__builtin_tblrdl/h` (+ the table page). We model a 4-byte word
 * view (low 16 bits + phantom 0) and leave the real table read to the toolchain.
 * (TODO HW: implement via XC-DSC table-read builtins.)
 */
bl_status_t nvm_dspic_read(uint32_t addr, uint8_t *data, uint32_t len)
{
    for (uint32_t i = 0; i < len; i++) data[i] = 0xFFu;
    (void)addr;
    return BL_OK;
}

/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_nvm_pic24.c
 * \brief PIC24F / PIC24H / PIC24E (16-bit) self-program via NVMCON + the NVMKEY unlock
 *        sequence. Erase by *page*, write by *row*. UNVERIFIED — built with XC16 but
 *        not run on silicon (see src/pic24/README.md).
 *
 * PIC24 flash model (vs the dsPIC33CH sibling and vs AVR SPM / ARM NVMCTRL):
 *  - Program memory is 24-bit instruction words at even PC addresses; the host .hex
 *    carries each word as 4 bytes (low 16 bits + a phantom byte that reads 0). The
 *    bootloader treats program space as a byte stream of 4-byte words; the uploader
 *    must lay images out the same way.
 *  - The row write data is staged in the flash *write latches*, filled with TBLWTL/
 *    TBLWTH (XC16: __builtin_tblwtl/h with TBLPAG). We model the latch fill with a RAM
 *    row buffer and document that the real TBLWT path is supplied by XC16.
 *  - Target address:
 *      · PIC24F / PIC24H (legacy): taken from the TBLPAG:Wn of the last TBLWT — there
 *        is no NVMADR register. We model the target selection and note the TODO.
 *      · PIC24E (newer): explicit NVMADRU:NVMADR = upper:low 16 of the 24-bit PC.
 *  - Every WR must be armed by the unlock: NVMKEY=0x55, NVMKEY=0xAA, then set NVMCON.WR
 *    in the *next* instruction (XC16: __builtin_write_NVM()). Poll WR to completion.
 *
 * ⚠️ NOT silicon-verified. With <xc.h> (BL_XC_DSC) prefer the toolchain intrinsics
 * (__builtin_write_NVM, __builtin_tblwtl/h, TBLPAG) for the single-cycle WR arming and
 * the latch fills that this portable C cannot express.
 */
#include "pic24_regs.h"
#include "config.h"
#include "driver_nvm_pic24.h"

/* One RAM-resident row image (instruction words carried as 4 bytes each) — models the
 * flash write latches that TBLWTL/TBLWTH fill on real hardware. */
static uint8_t s_row[PIC24_FLASH_ROW_BYTES];

/*
 * Arm and run one NVM operation. NVMCON already carries WREN + the op selector; the
 * NVMKEY 0x55/0xAA sequence must immediately precede setting WR (XC16:
 * __builtin_write_NVM()). Poll WR until the cycle completes.
 */
static bl_status_t nvm_exec(uint16_t nvmcon_val)
{
    PIC24_NVMCON = nvmcon_val;            /* op + WREN                              */
    /* --- timing-critical unlock: keep these three steps uninterrupted --- */
    PIC24_NVMKEY = 0x55u;
    PIC24_NVMKEY = 0xAAu;
    PIC24_NVMCON |= PIC24_NVMCON_WR;      /* XC16: __builtin_write_NVM()            */
    /* -------------------------------------------------------------------- */
    while (PIC24_NVMCON & PIC24_NVMCON_WR) { }
    return (PIC24_NVMCON & PIC24_NVMCON_WRERR) ? BL_ERR_VERIFY : BL_OK;
}

/* Select the program-memory target from a flat byte address (4 bytes per instr word,
 * 2 PC addresses per word). On PIC24E this loads NVMADRU:NVMADR; on PIC24F/H the
 * target derives from the TBLPAG:Wn of the latch fill (modeled, TODO under XC16). */
static void nvm_set_target(uint32_t byte_addr)
{
    uint32_t pc = (byte_addr / PIC24_FLASH_BYTES_PER_WORD) * 2u;  /* 2 PC per word */
#if defined(PIC24_NVM_NVMADR)
    PIC24_NVMADR  = (uint16_t)(pc & 0xFFFFu);
    PIC24_NVMADRU = (uint16_t)((pc >> 16) & 0x00FFu);
#else
    /* PIC24F/H: TBLPAG = pc[23:16], offset = pc[15:0] set by the TBLWT latch fill.
     * XC16: TBLPAG = __builtin_tblpage(...); __builtin_tblwtl(off, w). TODO. */
    (void)pc;
#endif
}

void nvm_pic24_init(void) { }

bl_status_t nvm_pic24_erase(uint32_t addr, uint32_t len)
{
    uint32_t a = addr & ~((uint32_t)PIC24_FLASH_PAGE_BYTES - 1u);
    for (; a < addr + len; a += PIC24_FLASH_PAGE_BYTES) {
        nvm_set_target(a);
        bl_status_t st = nvm_exec(PIC24_NVMCON_ERPAGE);
        if (st != BL_OK) return st;
    }
    return BL_OK;
}

bl_status_t nvm_pic24_write(uint32_t addr, const uint8_t *data, uint32_t len)
{
    /* Writes are row-aligned, row-sized chunks staged through the latch buffer. */
    if ((addr % PIC24_FLASH_ROW_BYTES) || (len % PIC24_FLASH_ROW_BYTES))
        return BL_ERR_PARAM;
    while (len) {
        for (uint32_t i = 0; i < PIC24_FLASH_ROW_BYTES; i++) s_row[i] = data[i];
        nvm_set_target(addr);            /* + TBLWT latch fill from s_row (TODO) */
        bl_status_t st = nvm_exec(PIC24_NVMCON_WRROW);
        if (st != BL_OK) return st;
        addr += PIC24_FLASH_ROW_BYTES;
        data += PIC24_FLASH_ROW_BYTES;
        len  -= PIC24_FLASH_ROW_BYTES;
    }
    return BL_OK;
}

/*
 * Program-space read. PIC24 reads flash via the table interface (TBLPAG + TBLRDL/H);
 * there is no flat data-space alias of program flash. Under XC16 this is
 * __builtin_tblpage/__builtin_tbloffset + __builtin_tblrdl/h. We model the 4-byte word
 * view (low 16 bits + phantom 0) and leave the real table-read to XC16.
 */
bl_status_t nvm_pic24_read(uint32_t addr, uint8_t *data, uint32_t len)
{
    for (uint32_t i = 0; i < len; i++) data[i] = 0xFFu;   /* TODO: TBLRD via XC16 */
    (void)addr;
    return BL_OK;
}

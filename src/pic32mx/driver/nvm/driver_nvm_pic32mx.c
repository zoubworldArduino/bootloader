/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_nvm_pic32mx.c
 * \brief PIC32MX795F512L (MIPS32 M4K) self-program via NVMCON + the NVMKEY unlock
 *        sequence. Erase by *page* (4 KB), write by *row* (512 B sourced from RAM
 *        through NVMSRCADDR), with a word-program fallback path.
 *
 * PIC32 flash model (vs AVR SPM / ARM NVMCTRL/FPEC / dsPIC NVMCON):
 *  - NVMADDR takes a *physical* address. The HAL works in virtual KSEG0 addresses
 *    (0x9D......); we mask bits 31..29 (PIC32_KVA_TO_PA) before loading NVMADDR.
 *  - Each program/erase is armed by the unlock: NVMKEY = 0 (recommended), then
 *    NVMKEY = 0xAA996655, then NVMKEY = 0x556699AA, then set NVMCON.WR — these
 *    writes must be an uninterrupted sequence. XC32 provides NVMunlock() helpers /
 *    the system-service call; we open-code the canonical register sequence and
 *    disable interrupts around it (here a NOP — the bootloader runs with IRQs off).
 *  - Row program sources 512 bytes from RAM via NVMSRCADDR (also a *physical*
 *    address). Page erase uses NVMADDR only.
 *  - Poll NVMCON.WR until clear; WRERR/LVDERR flag a failed cycle.
 *
 * Reads use the KSEG1 (uncached) flat alias of program flash — on PIC32 program
 * flash is directly load-addressable (no table interface like dsPIC), so a verify
 * read is a plain pointer dereference through the uncached segment.
 */
#include "pic32mx_regs.h"
#include "config.h"
#include "driver_nvm_pic32mx.h"

/* One RAM-resident row image used as the NVMSRCADDR source for row writes. */
static uint8_t s_row[PIC32_FLASH_ROW_BYTES] __attribute__((aligned(4)));

/*
 * Arm and run one NVM operation. The NVMKEY 0xAA996655/0x556699AA sequence must
 * immediately precede setting WR. We set NVMOP + WREN, run the unlock, set WR via
 * NVMCONSET, then poll WR. Returns BL_ERR_VERIFY on WRERR/LVDERR.
 */
static bl_status_t nvm_exec(uint32_t op)
{
    NVMCON = PIC32_NVMCON_WREN | (op & PIC32_NVMCON_NVMOP_MASK);
    /* --- timing-critical unlock: keep these writes uninterrupted --- */
    NVMKEY = 0u;
    NVMKEY = PIC32_NVMKEY1;
    NVMKEY = PIC32_NVMKEY2;
    NVMCONSET = PIC32_NVMCON_WR;      /* XC32: NVMConSetWRBit() / system service */
    /* -------------------------------------------------------------- */
    while (NVMCON & PIC32_NVMCON_WR) { }
    NVMCONCLR = PIC32_NVMCON_WREN;    /* clear WREN after the cycle */
    return (NVMCON & (PIC32_NVMCON_WRERR | PIC32_NVMCON_LVDERR)) ? BL_ERR_VERIFY : BL_OK;
}

void nvm_pic32_init(void) { }

bl_status_t nvm_pic32_erase(uint32_t addr, uint32_t len)
{
    uint32_t a = addr & ~((uint32_t)PIC32_FLASH_PAGE_BYTES - 1u);
    for (; a < addr + len; a += PIC32_FLASH_PAGE_BYTES) {
        NVMADDR = PIC32_KVA_TO_PA(a);          /* physical page address */
        bl_status_t st = nvm_exec(PIC32_NVMOP_ERPAGE);
        if (st != BL_OK) return st;
    }
    return BL_OK;
}

bl_status_t nvm_pic32_write(uint32_t addr, const uint8_t *data, uint32_t len)
{
    /* Writes are row-aligned, row-sized chunks sourced from a RAM buffer. */
    if ((addr % PIC32_FLASH_ROW_BYTES) || (len % PIC32_FLASH_ROW_BYTES))
        return BL_ERR_PARAM;
    while (len) {
        for (uint32_t i = 0; i < PIC32_FLASH_ROW_BYTES; i++) s_row[i] = data[i];
        NVMADDR    = PIC32_KVA_TO_PA(addr);                       /* dest (PA) */
        NVMSRCADDR = PIC32_KVA_TO_PA((uintptr_t)s_row);           /* src  (PA) */
        bl_status_t st = nvm_exec(PIC32_NVMOP_WRROW);
        if (st != BL_OK) return st;
        addr += PIC32_FLASH_ROW_BYTES;
        data += PIC32_FLASH_ROW_BYTES;
        len  -= PIC32_FLASH_ROW_BYTES;
    }
    return BL_OK;
}

/*
 * Program-space read. PIC32 program flash is directly load-addressable; we read
 * through the uncached KSEG1 alias of the requested KSEG0 address so a verify sees
 * post-write contents (bypassing the cache).
 */
bl_status_t nvm_pic32_read(uint32_t addr, uint8_t *data, uint32_t len)
{
    uint32_t pa = PIC32_KVA_TO_PA(addr);
    const volatile uint8_t *p = (const volatile uint8_t *)(uintptr_t)PIC32_PA_TO_KVA1(pa);
    for (uint32_t i = 0; i < len; i++) data[i] = p[i];
    return BL_OK;
}

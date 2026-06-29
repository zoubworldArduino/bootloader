/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file dspic33e_regs.h
 * \brief Microchip dsPIC33E "EP" (16-bit DSC, enhanced dsPIC33E core) SFR map for the
 *        bootloader. SFR *addresses* are transcribed from the XC16 v2.10 device linker
 *        script p33EP256MU806.gld (authoritative); the bit/NVMOP values are from the
 *        dsPIC33E Flash-Programming family reference manual. NOT compile-verified vs HW.
 *
 * When a real Microchip XC16 toolchain is available the canonical path is
 * `#include <xc.h>` (selected by BL_XC_DSC). Otherwise the minimal hand header below
 * keeps the port parseable as real code.
 *
 * dsPIC33E flash model (a hybrid between the 33F latch model and the 33C flat model):
 *  - The destination program address IS register-selected: NVMADR (low 16) + NVMADRU
 *    (upper bits of the 24-bit PC). There is NO NVMSRCADR — the row data is loaded into
 *    the volatile write *latches* with TBLWTL/TBLWTH (latch page TBLPAG=0xFA) before
 *    the WR cycle, like the 33F.
 *  - Program memory is 24-bit instruction words at even PC addresses; the host .hex
 *    carries each word as 4 bytes (low 16 bits + a phantom byte that reads 0).
 *  - Erase by *page* (512 instruction words); program by *row* (128 instruction words).
 *  - Every WR is armed by the NVMKEY 0x55/0xAA unlock immediately preceding the WR set
 *    (XC16: __builtin_write_NVM()).
 */
#ifndef DSPIC33E_REGS_H
#define DSPIC33E_REGS_H

#if defined(BL_XC_DSC)
#  include <xc.h>
#else

#include <stdint.h>

#define DSP_SFR(addr)     (*(volatile uint16_t *)(uintptr_t)(addr))

/* ------------------------------------------------------------------ NVM ----
 * Flash Controller. Addresses: NVMCON=0x728, NVMADR=0x72A, NVMADRU=0x72C,
 * NVMKEY=0x72E, TBLPAG=0x32 (p33EP256MU806.gld).
 */
#define DSP_NVMCON        DSP_SFR(0x0728)  /**< control: WR, WREN, NVMOP[...]    */
#define DSP_NVMADR        DSP_SFR(0x072A)  /**< target program addr, low 16      */
#define DSP_NVMADRU       DSP_SFR(0x072C)  /**< target program addr, upper bits  */
#define DSP_NVMKEY        DSP_SFR(0x072E)  /**< write 0x55 then 0xAA to unlock   */
#define DSP_TBLPAG        DSP_SFR(0x0032)  /**< table page (0xFA = write latches)*/

/* NVMCON bits */
#define DSP_NVMCON_WR     (1u << 15)
#define DSP_NVMCON_WREN   (1u << 14)
#define DSP_NVMCON_WRERR  (1u << 13)

/* NVMCON.NVMOP operation selectors (dsPIC33E FRM, low byte; OR'd with WREN). */
#define DSP_NVMOP_WRROW   0x0001u          /**< program one row (128 instr words)*/
#define DSP_NVMOP_ERPAGE  0x0003u          /**< erase one page (512 instr words) */

/* Latch page used by TBLWTL/TBLWTH to fill the row write latches. */
#define DSP_NVM_LATCH_PAGE 0x00FAu

/* Geometry — representative for 33EP256MU806 (256 KB program). */
#define DSP_FLASH_BASE        0x000000u
#define DSP_FLASH_INSTR_WORDS 0x015500u    /**< ~256 KB / (2 PC per 3-byte word) */
#define DSP_FLASH_ROW_INSTR   128u         /**< instruction words per row        */
#define DSP_FLASH_PAGE_INSTR  512u         /**< instruction words per page       */
#define DSP_FLASH_BYTES_PER_WORD 4u
#define DSP_FLASH_ROW_BYTES   (DSP_FLASH_ROW_INSTR  * DSP_FLASH_BYTES_PER_WORD)
#define DSP_FLASH_PAGE_BYTES  (DSP_FLASH_PAGE_INSTR * DSP_FLASH_BYTES_PER_WORD)

/* ---------------------------------------------------------------- UART1 ----
 * Classic dsPIC UART. Addresses: U1MODE=0x220, U1STA=0x222, U1TXREG=0x224,
 * U1RXREG=0x226, U1BRG=0x228 (p33EP256MU806.gld).
 */
#define DSP_U1MODE        DSP_SFR(0x0220)
#define DSP_U1STA         DSP_SFR(0x0222)
#define DSP_U1TXREG       DSP_SFR(0x0224)
#define DSP_U1RXREG       DSP_SFR(0x0226)
#define DSP_U1BRG         DSP_SFR(0x0228)

#define DSP_U1MODE_UARTEN (1u << 15)
#define DSP_U1MODE_BRGH   (1u << 3)
#define DSP_U1STA_UTXEN   (1u << 10)
#define DSP_U1STA_URXDA   (1u << 0)
#define DSP_U1STA_TRMT    (1u << 8)
#define DSP_U1STA_UTXBF   (1u << 9)

/* ----------------------------------------------------------------- PORT ----
 * PORTB status LED. Addresses: TRISB=0xE10, PORTB=0xE12, LATB=0xE14
 * (p33EP256MU806.gld). TRIS=0 → output, drive via LAT.
 */
#define DSP_TRISB         DSP_SFR(0x0E10)
#define DSP_PORTB         DSP_SFR(0x0E12)
#define DSP_LATB          DSP_SFR(0x0E14)

#endif /* BL_XC_DSC */
#endif /* DSPIC33E_REGS_H */

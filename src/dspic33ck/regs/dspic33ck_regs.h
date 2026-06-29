/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file dspic33ck_regs.h
 * \brief Microchip dsPIC33CK (16-bit DSC, single-core dsPIC33C) SFR map for the
 *        bootloader. SFR *addresses* are transcribed from the XC16 v2.10 device linker
 *        script p33CK64MP105.gld (authoritative); the bit/NVMOP values are from the
 *        dsPIC33C Flash-Programming family reference manual. NOT compile-verified vs HW.
 *
 * dsPIC33CK relative to the dual-core dsPIC33CH (src/dspic, master core):
 *  - Same FLAT NVM model (NVMADR/NVMADRU destination + NVMSRCADR RAM source for row
 *    writes) but at DIFFERENT addresses (NVMCON=0x8D0 vs 0x728 on 33CH).
 *  - DIFFERENT UART: the dsPIC33CK uses the NEW high-baud UART peripheral (UxMODE/
 *    UxMODEH/UxSTA/UxSTAH halves, FIFO status bits in UxSTAH), not the classic
 *    U1MODE/U1STA block of 33CH/33F/33E. Hence a separate port tree (src/dspic33ck).
 *  - Single-core: no master/slave panels (cf 33CH's slave flash). The whole program
 *    flash is directly programmable.
 *
 * When a real Microchip XC16 toolchain is available the canonical path is
 * `#include <xc.h>` (selected by BL_XC_DSC). Otherwise the hand header below is used.
 */
#ifndef DSPIC33CK_REGS_H
#define DSPIC33CK_REGS_H

#if defined(BL_XC_DSC)
#  include <xc.h>
#else

#include <stdint.h>

#define DSP_SFR(addr)     (*(volatile uint16_t *)(uintptr_t)(addr))

/* ------------------------------------------------------------------ NVM ----
 * Flash Controller (flat NVMADR/NVMSRCADR variant). Addresses: NVMCON=0x8D0,
 * NVMADR=0x8D2, NVMADRU=0x8D4, NVMKEY=0x8D6, NVMSRCADR(L)=0x8D8 (p33CK64MP105.gld).
 */
#define DSP_NVMCON        DSP_SFR(0x08D0)  /**< control: WR, WREN, NVMOP[3:0]    */
#define DSP_NVMADR        DSP_SFR(0x08D2)  /**< target program addr, low 16      */
#define DSP_NVMADRU       DSP_SFR(0x08D4)  /**< target program addr, upper bits  */
#define DSP_NVMKEY        DSP_SFR(0x08D6)  /**< write 0x55 then 0xAA to unlock   */
#define DSP_NVMSRCADR     DSP_SFR(0x08D8)  /**< RAM source addr (row write)      */

/* NVMCON bits */
#define DSP_NVMCON_WR     (1u << 15)
#define DSP_NVMCON_WREN   (1u << 14)
#define DSP_NVMCON_WRERR  (1u << 13)

/* NVMCON.NVMOP[3:0] operation selectors (dsPIC33C, same as 33CH). */
#define DSP_NVMOP_WRROW   0x0004u          /**< write one flash row              */
#define DSP_NVMOP_ERPAGE  0x0003u          /**< erase one flash page             */
#define DSP_NVMOP_WRWORD  0x0001u          /**< write one (double) word          */

/* Geometry — representative for 33CK64MP105 (64 KB program). */
#define DSP_FLASH_BASE        0x000000u
#define DSP_FLASH_INSTR_WORDS 0x005680u    /**< ~64 KB / (2 PC per 3-byte word)  */
#define DSP_FLASH_ROW_INSTR   128u         /**< instruction words per row        */
#define DSP_FLASH_PAGE_INSTR  512u         /**< instruction words per page       */
#define DSP_FLASH_BYTES_PER_WORD 4u
#define DSP_FLASH_ROW_BYTES   (DSP_FLASH_ROW_INSTR  * DSP_FLASH_BYTES_PER_WORD)
#define DSP_FLASH_PAGE_BYTES  (DSP_FLASH_PAGE_INSTR * DSP_FLASH_BYTES_PER_WORD)

/* -------------------------------------------------------- UART1 (new IP) ---
 * dsPIC33CK high-baud UART. Addresses: U1MODE=0x238, U1MODEH=0x23A, U1STA=0x23C,
 * U1STAH=0x23E, U1BRG=0x240, U1RXREG=0x244, U1TXREG=0x248 (p33CK64MP105.gld).
 * Bit layout from the device header (p33CK64MP105.h, UNVERIFIED vs HW):
 */
#define DSP_U1MODE        DSP_SFR(0x0238)
#define DSP_U1MODEH       DSP_SFR(0x023A)
#define DSP_U1STA         DSP_SFR(0x023C)
#define DSP_U1STAH        DSP_SFR(0x023E)
#define DSP_U1BRG         DSP_SFR(0x0240)
#define DSP_U1RXREG       DSP_SFR(0x0244)
#define DSP_U1TXREG       DSP_SFR(0x0248)

/* U1MODE bits (new UART): MOD[3:0]=0 → async 8-bit, no parity. */
#define DSP_U1MODE_UARTEN (1u << 15)       /**< UART enable                      */
#define DSP_U1MODE_UTXEN  (1u << 5)        /**< transmit enable                  */
#define DSP_U1MODE_URXEN  (1u << 4)        /**< receive enable                   */
#define DSP_U1MODE_BRGH   (1u << 7)        /**< high-speed baud clock            */
/* U1STA bit */
#define DSP_U1STA_TRMT    (1u << 7)        /**< transmit shift register empty    */
/* U1STAH FIFO status bits */
#define DSP_U1STAH_URXBE  (1u << 1)        /**< receive buffer empty             */
#define DSP_U1STAH_UTXBF  (1u << 4)        /**< transmit buffer full             */

/* ----------------------------------------------------------------- PORT ----
 * PORTB status LED. Addresses: TRISB=0xE1E, PORTB=0xE20, LATB=0xE22
 * (p33CK64MP105.gld). TRIS=0 → output, drive via LAT.
 */
#define DSP_TRISB         DSP_SFR(0x0E1E)
#define DSP_PORTB         DSP_SFR(0x0E20)
#define DSP_LATB          DSP_SFR(0x0E22)

#endif /* BL_XC_DSC */
#endif /* DSPIC33CK_REGS_H */

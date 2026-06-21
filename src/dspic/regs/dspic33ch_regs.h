/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file dspic33ch_regs.h
 * \brief MINIMAL, UNVERIFIED Microchip dsPIC33CH512MP508 (16-bit DSC) SFR map for
 *        the bootloader's master core. Datasheet-transcribed; NOT compile-verified.
 *
 * ⚠️ Placeholder: there is no XC16 compiler / no Microchip device headers on this
 * machine. When XC16 is installed, the canonical path is `#include <xc.h>` (which
 * supplies all SFR structs/bits for the selected -mcpu); this header then becomes
 * unnecessary. We keep a hand header so the port reads as real code. See README.md.
 *
 * dsPIC particulars encoded here:
 *  - 16-bit data SFRs, mapped into the lower data space (near 0x0000..0x1FFF).
 *  - Program flash is addressed in 24-bit *instruction words* but laid out as
 *    word-pairs: even PC addresses hold the low 16 bits, the odd "phantom" byte of
 *    the high word reads 0. The NVM engine programs by *row* and erases by *page*.
 *  - Self-program via NVMCON + the NVMKEY unlock sequence (0x55, 0xAA, set WR).
 *  - dsPIC33CH uses the *flat* NVM addressing variant: NVMADR (low 16) + NVMADRU
 *    (upper bits of the 24-bit program address) select the target row/page; the
 *    row data is sourced from RAM via NVMSRCADR (or via the TBLWT latch on classic
 *    parts — we model the NVMADR/NVMSRCADR variant, documented in driver/flash).
 *
 * Addresses below follow the dsPIC33CH512MP508 family reference manual (master
 * core SFR block). They are UNVERIFIED here.
 */
#ifndef DSPIC33CH_REGS_H
#define DSPIC33CH_REGS_H

/* When a real Microchip XC-DSC/XC16 toolchain is available (define BL_XC_DSC at
 * build time), use the canonical device header — it supplies every SFR for the
 * selected -mcpu, register-accurate. Otherwise fall back to the minimal hand
 * header below so the port still reads/parses as real code without the toolchain. */
#if defined(BL_XC_DSC)
#  include <xc.h>
#else

#include <stdint.h>

/* dsPIC SFRs are 16-bit, in near data space. */
#define DSP_SFR(addr)     (*(volatile uint16_t *)(uintptr_t)(addr))

/* ------------------------------------------------------------------ NVM ----
 * Flash Controller (master core). Erase page / write row, NVMKEY unlock.
 */
#define DSP_NVMCON        DSP_SFR(0x0728)  /**< control: WR, WREN, NVMOP[3:0]   */
#define DSP_NVMKEY        DSP_SFR(0x072E)  /**< write 0x55 then 0xAA to unlock  */
#define DSP_NVMADR        DSP_SFR(0x0730)  /**< target program addr, low 16     */
#define DSP_NVMADRU       DSP_SFR(0x0732)  /**< target program addr, upper bits */
#define DSP_NVMSRCADR     DSP_SFR(0x0734)  /**< RAM source addr (row write)     */

/* NVMCON bits */
#define DSP_NVMCON_WR     (1u << 15)       /**< start the program/erase cycle   */
#define DSP_NVMCON_WREN   (1u << 14)       /**< write enable                    */
#define DSP_NVMCON_WRERR  (1u << 13)       /**< write error (sticky)            */

/* NVMCON.NVMOP[3:0] operation selectors (dsPIC33CH).  */
#define DSP_NVMOP_WRROW   0x0004u          /**< write one flash row             */
#define DSP_NVMOP_ERPAGE  0x0003u          /**< erase one flash page            */
#define DSP_NVMOP_WRWORD  0x0001u          /**< write one (double) word         */

/* Geometry — dsPIC33CH512MP508 (master sees the full 512 KB program flash). */
#define DSP_FLASH_BASE        0x000000u    /**< program flash, instruction PC=0 */
#define DSP_FLASH_INSTR_WORDS (0x02C000u)  /**< 512 KB / (2 PC per 3-byte word) */
#define DSP_FLASH_ROW_INSTR   128u         /**< instruction words per row       */
#define DSP_FLASH_PAGE_INSTR  512u         /**< instruction words per page      */
/* Byte-addressing helper for the HAL/host view: each instruction word = 2 PC,
 * carried as 4 bytes in the .hex (low word + phantom). We use 4 bytes/word. */
#define DSP_FLASH_BYTES_PER_WORD 4u
#define DSP_FLASH_ROW_BYTES   (DSP_FLASH_ROW_INSTR  * DSP_FLASH_BYTES_PER_WORD)
#define DSP_FLASH_PAGE_BYTES  (DSP_FLASH_PAGE_INSTR * DSP_FLASH_BYTES_PER_WORD)

/* ---------------------------------------------------------------- UART1 ----
 * Used as the bootloader transport. Polled TX/RX.
 */
#define DSP_U1MODE        DSP_SFR(0x0250)  /**< enable, mode bits               */
#define DSP_U1STA         DSP_SFR(0x0252)  /**< status: TRMT/UTXBF/URXDA        */
#define DSP_U1TXREG       DSP_SFR(0x0254)  /**< transmit register               */
#define DSP_U1RXREG       DSP_SFR(0x0256)  /**< receive register                */
#define DSP_U1BRG         DSP_SFR(0x0258)  /**< baud rate generator             */

/* U1MODE bits */
#define DSP_U1MODE_UARTEN (1u << 15)       /**< UART enable                     */
#define DSP_U1MODE_BRGH   (1u << 3)        /**< high-speed baud (÷4 vs ÷16)     */
/* U1STA bits */
#define DSP_U1STA_UTXEN   (1u << 10)       /**< transmit enable                 */
#define DSP_U1STA_URXDA   (1u << 0)        /**< receive data available          */
#define DSP_U1STA_TRMT    (1u << 8)        /**< transmit shift register empty   */
#define DSP_U1STA_UTXBF   (1u << 9)        /**< transmit buffer full            */

/* ----------------------------------------------------------------- PORT ----
 * PORTD used for the status LED in the default config. TRIS=direction (0=out),
 * LAT=output latch, PORT=input read.
 */
#define DSP_TRISD         DSP_SFR(0x0E40)
#define DSP_PORTD         DSP_SFR(0x0E42)
#define DSP_LATD          DSP_SFR(0x0E44)

#endif /* BL_XC_DSC */
#endif /* DSPIC33CH_REGS_H */

/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file dspic33f_regs.h
 * \brief Microchip dsPIC33F "FJ" (16-bit DSC, original dsPIC33F core) SFR map for the
 *        bootloader. SFR *addresses* are transcribed from the XC16 v2.10 device linker
 *        script p33FJ64GP706.gld (authoritative); the bit/NVMOP values are from the
 *        dsPIC33F Flash-Programming family reference manual. NOT compile-verified vs HW.
 *
 * When a real Microchip XC16 toolchain is available the canonical path is
 * `#include <xc.h>` (selected by BL_XC_DSC), which supplies every SFR for the chosen
 * -mcpu, register-accurate. Otherwise the minimal hand header below keeps the port
 * parseable as real code.
 *
 * dsPIC33F flash model (differs from the 33C/CK/CH flat NVMADR variant):
 *  - There are NO NVMADR/NVMADRU/NVMSRCADR registers. The destination program address
 *    is selected through the TABLE interface (TBLPAG : table-pointer offset) and the
 *    row data is loaded into the volatile write *latches* with TBLWTL/TBLWTH before the
 *    NVMCON.WR cycle. Under XC16 the canonical intrinsics are __builtin_tblwtl /
 *    __builtin_tblwth (+ __builtin_write_NVM for the unlock+WR), which we use here.
 *  - Program memory is 24-bit instruction words at even PC addresses; the host .hex
 *    carries each word as 4 bytes (low 16 bits + a phantom byte that reads 0).
 *  - Erase by *page* (512 instruction words); program by *row* (64 instruction words).
 */
#ifndef DSPIC33F_REGS_H
#define DSPIC33F_REGS_H

#if defined(BL_XC_DSC)
#  include <xc.h>
#else

#include <stdint.h>

/* dsPIC SFRs are 16-bit, in near data space. */
#define DSP_SFR(addr)     (*(volatile uint16_t *)(uintptr_t)(addr))

/* ------------------------------------------------------------------ NVM ----
 * Flash Controller. Erase page / write row via the TBLWT latches + NVMKEY unlock.
 * Addresses: p33FJ64GP706.gld (NVMCON=0x760, NVMKEY=0x766, TBLPAG=0x032).
 */
#define DSP_NVMCON        DSP_SFR(0x0760)  /**< control: WR, WREN, NVMOP[...]    */
#define DSP_NVMKEY        DSP_SFR(0x0766)  /**< write 0x55 then 0xAA to unlock   */
#define DSP_TBLPAG        DSP_SFR(0x0032)  /**< table page (upper 8 bits of PC)  */

/* NVMCON bits (common dsPIC layout). */
#define DSP_NVMCON_WR     (1u << 15)       /**< start the program/erase cycle    */
#define DSP_NVMCON_WREN   (1u << 14)       /**< write enable                     */
#define DSP_NVMCON_WRERR  (1u << 13)       /**< write error (sticky)             */

/* NVMCON.NVMOP operation selectors (dsPIC33F FRM, low byte; OR'd with WREN). */
#define DSP_NVMOP_WRROW   0x0001u          /**< program one row (64 instr words) */
#define DSP_NVMOP_WRWORD  0x0003u          /**< program one word                 */
#define DSP_NVMOP_ERPAGE  0x0042u          /**< erase one page (512 instr words) */

/* Geometry — representative for 33FJ64GP706 (64 KB program). flash_size is
 * informational for the HAL memmap; per-part totals differ (see config.h). */
#define DSP_FLASH_BASE        0x000000u    /**< program flash, instruction PC=0  */
#define DSP_FLASH_INSTR_WORDS 0x005500u    /**< ~64 KB / (2 PC per 3-byte word)  */
#define DSP_FLASH_ROW_INSTR   64u          /**< instruction words per row        */
#define DSP_FLASH_PAGE_INSTR  512u         /**< instruction words per page       */
#define DSP_FLASH_BYTES_PER_WORD 4u        /**< host view: 4 bytes per instr word*/
#define DSP_FLASH_ROW_BYTES   (DSP_FLASH_ROW_INSTR  * DSP_FLASH_BYTES_PER_WORD)
#define DSP_FLASH_PAGE_BYTES  (DSP_FLASH_PAGE_INSTR * DSP_FLASH_BYTES_PER_WORD)

/* ---------------------------------------------------------------- UART1 ----
 * Classic dsPIC33F UART. Addresses: U1MODE=0x220, U1STA=0x222, U1TXREG=0x224,
 * U1RXREG=0x226, U1BRG=0x228 (p33FJ64GP706.gld). Polled TX/RX.
 */
#define DSP_U1MODE        DSP_SFR(0x0220)
#define DSP_U1STA         DSP_SFR(0x0222)
#define DSP_U1TXREG       DSP_SFR(0x0224)
#define DSP_U1RXREG       DSP_SFR(0x0226)
#define DSP_U1BRG         DSP_SFR(0x0228)

/* U1MODE bits */
#define DSP_U1MODE_UARTEN (1u << 15)       /**< UART enable                      */
#define DSP_U1MODE_BRGH   (1u << 3)        /**< high-speed baud (÷4 vs ÷16)      */
/* U1STA bits */
#define DSP_U1STA_UTXEN   (1u << 10)       /**< transmit enable                  */
#define DSP_U1STA_URXDA   (1u << 0)        /**< receive data available           */
#define DSP_U1STA_TRMT    (1u << 8)        /**< transmit shift register empty    */
#define DSP_U1STA_UTXBF   (1u << 9)        /**< transmit buffer full             */

/* ----------------------------------------------------------------- PORT ----
 * PORTB used for the status LED in the default config. Addresses: TRISB=0x2C6,
 * PORTB=0x2C8, LATB=0x2CA (p33FJ64GP706.gld). TRIS=0 → output, drive via LAT.
 */
#define DSP_TRISB         DSP_SFR(0x02C6)
#define DSP_PORTB         DSP_SFR(0x02C8)
#define DSP_LATB          DSP_SFR(0x02CA)

#endif /* BL_XC_DSC */
#endif /* DSPIC33F_REGS_H */

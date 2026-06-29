/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file pic24_regs.h
 * \brief MINIMAL, UNVERIFIED Microchip PIC24F / PIC24H / PIC24E (16-bit) SFR map for
 *        the bootloader. Datasheet/DFP-transcribed; NOT compile-verified for behaviour.
 *
 * PIC24 is the MCU sibling of dsPIC33: same XC16 toolchain, same 24-bit word-addressed
 * program flash, same NVMCON flash controller armed by the NVMKEY 0x55/0xAA unlock,
 * same UART1 IP. It differs from a DSC only by lacking the DSP engine — irrelevant to a
 * bootloader. This header mirrors src/dspic/regs/dspic33ch_regs.h but with the real
 * PIC24 SFR addresses + NVM geometry, read from the per-part DFP .PIC and XC16 gld:
 *
 *   PIC24F-GA-GB_DFP 1.10.375  /  PIC24F-DA-GB_DFP 1.4.231  (PIC24FJ*)
 *   dsPIC33F-GP-MC_DFP 1.4.235                              (PIC24HJ*)
 *   dsPIC33E-...-MU_DFP 1.6.297                             (PIC24EP*)
 *
 * ⚠️ The canonical path on a real toolchain is `#include <xc.h>` (guarded by
 * BL_XC_DSC) — it supplies every SFR struct/bit for the selected -mcpu. We keep a
 * hand header so the port reads/parses/links as real code; the build script does NOT
 * define BL_XC_DSC, so it compiles this fallback with the numeric SFR addresses below.
 *
 * --- Sub-family divergence (handled per `__PIC24F__/__PIC24H__/__PIC24E__`) ----------
 *  PIC24F & PIC24H share the *legacy* SFR map and the table-latch NVM model:
 *      NVMCON @0x760, NVMKEY @0x766 — no NVMADR register. The write/erase target PC is
 *      taken from the TBLPAG:Wn of the last TBLWT latch fill. Erase page = 512 instr
 *      words, program row = 64 instr words.
 *  PIC24E uses the *newer* (dsPIC33E-class) map with an explicit address register:
 *      NVMCON @0x728, NVMADR @0x72A, NVMADRU @0x72C, NVMKEY @0x72E. Erase page = 1024
 *      instr words, program row = 128 instr words. (Latches still filled via TBLWT.)
 *  UART1 sits at the same low offsets on all three (0x220..0x228). The status-LED PORT
 *  block moves: PIC24F/H PORTD @0x2D2.., PIC24E PORTD @0xE30...
 */
#ifndef PIC24_REGS_H
#define PIC24_REGS_H

#if defined(BL_XC_DSC)
#  include <xc.h>
#else

#include <stdint.h>

/* PIC24 SFRs are 16-bit, in near data space. */
#define PIC24_SFR(addr)   (*(volatile uint16_t *)(uintptr_t)(addr))

/* Family key: PIC24F and PIC24H are the legacy variant; PIC24E is the newer one. */
#if defined(__PIC24E__)
#  define PIC24_NVM_NVMADR   1   /**< has explicit NVMADR/NVMADRU target registers */
#else
#  define PIC24_NVM_LATCH    1   /**< legacy: target = TBLPAG:Wn of last TBLWT      */
#endif

/* ------------------------------------------------------------------ NVM ----
 * Flash Controller. Erase page / write row, armed by the NVMKEY 0x55/0xAA unlock.
 */
#if defined(__PIC24E__)
#  define PIC24_NVMCON    PIC24_SFR(0x0728)  /**< control: WR, WREN, WRERR, NVMOP   */
#  define PIC24_NVMADR    PIC24_SFR(0x072A)  /**< target program addr, low 16       */
#  define PIC24_NVMADRU   PIC24_SFR(0x072C)  /**< target program addr, upper 8      */
#  define PIC24_NVMKEY    PIC24_SFR(0x072E)  /**< write 0x55 then 0xAA to unlock    */
#else
#  define PIC24_NVMCON    PIC24_SFR(0x0760)  /**< control: WR, WREN, WRERR, NVMOP   */
#  define PIC24_NVMKEY    PIC24_SFR(0x0766)  /**< write 0x55 then 0xAA to unlock    */
#endif

/* NVMCON bits (same positions on all PIC24). */
#define PIC24_NVMCON_WR     (1u << 15)       /**< start the program/erase cycle     */
#define PIC24_NVMCON_WREN   (1u << 14)       /**< write enable                      */
#define PIC24_NVMCON_WRERR  (1u << 13)       /**< write error (sticky)              */

/* Full NVMCON values (WREN already set) for each operation — transcribed from the
 * family Flash-Programming reference manuals. UNVERIFIED. */
#if defined(__PIC24E__)
#  define PIC24_NVMCON_ERPAGE 0x4003u        /**< erase one page (1024 instr words) */
#  define PIC24_NVMCON_WRROW  0x4001u        /**< program one row (128 instr words) */
#else
#  define PIC24_NVMCON_ERPAGE 0x4042u        /**< erase one page (512 instr words)  */
#  define PIC24_NVMCON_WRROW  0x4001u        /**< program one row (64 instr words)  */
#endif

/* Flash geometry — instruction words. Erase by page, program by row. */
#if defined(__PIC24E__)
#  define PIC24_FLASH_ROW_INSTR   128u
#  define PIC24_FLASH_PAGE_INSTR  1024u
#else
#  define PIC24_FLASH_ROW_INSTR   64u
#  define PIC24_FLASH_PAGE_INSTR  512u
#endif

/* Program flash begins at PC 0x000000 (reset GOTO @0, IVT @4, user code @0x200).
 * Nominal family flash span for the HAL memmap (the real size comes from the gld;
 * this value is informational and does not drive linking). */
#define PIC24_FLASH_BASE        0x000000u
#if   defined(__PIC24E__)
#  define PIC24_FLASH_INSTR_WORDS 0x056000u  /**< up to 512 KB-class PIC24EP        */
#elif defined(__PIC24H__)
#  define PIC24_FLASH_INSTR_WORDS 0x02AC00u  /**< up to 256 KB-class PIC24HJ        */
#else
#  define PIC24_FLASH_INSTR_WORDS 0x055800u  /**< up to 512 KB-class PIC24FJ        */
#endif

/* Host/HAL byte view: each 24-bit instruction word is carried as 4 bytes in the .hex
 * (low 16 bits + a phantom byte reading 0). 4 bytes/word like the dsPIC port. */
#define PIC24_FLASH_BYTES_PER_WORD 4u
#define PIC24_FLASH_ROW_BYTES   (PIC24_FLASH_ROW_INSTR  * PIC24_FLASH_BYTES_PER_WORD)
#define PIC24_FLASH_PAGE_BYTES  (PIC24_FLASH_PAGE_INSTR * PIC24_FLASH_BYTES_PER_WORD)

/* ---------------------------------------------------------------- UART1 ----
 * Bootloader transport. Polled TX/RX. Same offsets on PIC24F/H/E.
 */
#define PIC24_U1MODE      PIC24_SFR(0x0220)  /**< enable, mode bits                 */
#define PIC24_U1STA       PIC24_SFR(0x0222)  /**< status: TRMT/UTXBF/URXDA          */
#define PIC24_U1TXREG     PIC24_SFR(0x0224)  /**< transmit register                 */
#define PIC24_U1RXREG     PIC24_SFR(0x0226)  /**< receive register                  */
#define PIC24_U1BRG       PIC24_SFR(0x0228)  /**< baud rate generator               */

/* U1MODE bits */
#define PIC24_U1MODE_UARTEN (1u << 15)       /**< UART enable                       */
#define PIC24_U1MODE_BRGH   (1u << 3)        /**< high-speed baud (÷4 vs ÷16)       */
/* U1STA bits */
#define PIC24_U1STA_UTXEN   (1u << 10)       /**< transmit enable                   */
#define PIC24_U1STA_URXDA   (1u << 0)        /**< receive data available            */
#define PIC24_U1STA_TRMT    (1u << 8)        /**< transmit shift register empty     */
#define PIC24_U1STA_UTXBF   (1u << 9)        /**< transmit buffer full              */

/* ----------------------------------------------------------------- PORT ----
 * PORTD used for the status LED. TRIS=direction (0=out), LAT=latch, PORT=read.
 * PIC24F/H block @0x2D2.., PIC24E block @0xE30...
 */
#if defined(__PIC24E__)
#  define PIC24_TRISD     PIC24_SFR(0x0E30)
#  define PIC24_PORTD     PIC24_SFR(0x0E32)
#  define PIC24_LATD      PIC24_SFR(0x0E34)
#else
#  define PIC24_TRISD     PIC24_SFR(0x02D2)
#  define PIC24_PORTD     PIC24_SFR(0x02D4)
#  define PIC24_LATD      PIC24_SFR(0x02D6)
#endif

#endif /* BL_XC_DSC */
#endif /* PIC24_REGS_H */

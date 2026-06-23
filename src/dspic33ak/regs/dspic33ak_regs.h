/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file dspic33ak_regs.h
 * \brief Microchip dsPIC33AK (dsPIC33A core, 16-bit DSC, NEW generation) SFR access
 *        for the bootloader. Targets the pin-compatible dsPIC33AK groups:
 *          - "TQFP/QFN-64-4" (64-pin): dsPIC33AK{256,512}{MC,MPS}{206,506}
 *          - "48p-2"        (48-pin): dsPIC33AK{256,512}{MC,MPS}{205,505}
 *        Same dsPIC33A core, same SFRs/drivers; only flash geometry differs by
 *        size (256K/512K), not by pin count.
 *
 * This is the dsPIC33A core — DIFFERENT from the older dsPIC33CH/33C:
 *  - SFRs are 32-bit wide (the device header types them `uint32_t __sfr__`), even
 *    though the data path is still 16/24-bit. Program addresses are a flat 24-bit
 *    linear space (no PSV paging for the NVM engine).
 *  - The new UART block: UxCON / UxSTAT / UxBRG / UxRXB / UxTXB (NOT the legacy
 *    U1MODE/U1STA). MODE[3:0]=0 is async 8-bit, ON enables, TXEN/RXEN gate.
 *  - The NVM engine: NVMCON (NVMOP[3:0], WREN, WR, WRERR, LOCK), NVMADR (24-bit),
 *    NVMDATA0..3 (quad-word write latch) and/or NVMSRCADR (RAM-sourced row). The
 *    unlock is the NVMKEY-less LOCK sequence on dsPIC33A — under XC-DSC it is the
 *    compiler builtin `__builtin_write_NVM()` / NVM_unlock helper (see driver).
 *
 * When the real Microchip XC-DSC toolchain is available (build defines BL_XC_DSC),
 * we include <xc.h>, which supplies every SFR struct/bit for the selected -mcpu.
 * Otherwise we fall back to a minimal hand map so the port still parses as real C.
 *
 * ⚠️ The flash GEOMETRY constants (page/row/base) are ALWAYS defined, OUTSIDE the
 * #if/#else — the HAL needs them regardless of which header path is taken. (This is
 * the trap we fixed earlier on dsPIC33CH / PIC18.)
 */
#ifndef DSPIC33AK_REGS_H
#define DSPIC33AK_REGS_H

#include <stdint.h>

/* --------------------------------------------------------------- GEOMETRY ----
 * Program-flash geometry of the dsPIC33AK family. ALWAYS defined (toolchain-
 * independent) so the HAL/driver compile whether or not <xc.h> is present.
 *
 * dsPIC33A program memory is a flat 24-bit linear space. Per the device linker
 * scripts the reset vector lives at 0x800000, the IVT at 0x800004 (0xFFC), and the
 * user program at 0x801000. The host .hex carries each 24-bit instruction word as
 * 4 bytes (low 16 bits + 8-bit phantom that reads 0), so the bootloader treats
 * program space as a stream of 4-byte words (2 PC addresses per word).
 *
 * Erase granularity = PAGE (2048 instruction words). Program granularity on
 * dsPIC33A is a quad-word (4 instruction words via NVMDATA0..3) or a RAM-sourced
 * row; we model a ROW write (page-of-rows) sourced from NVMSRCADR. Exact page/row
 * counts are datasheet values; verify against the dsPIC33AK family ref. manual.
 */
#define DSP_FLASH_LINEAR_BASE    0x00800000u  /* reset vector / flash window base   */
#define DSP_FLASH_PROG_BASE      0x00801000u  /* user program start (after IVT)     */
#define DSP_FLASH_BYTES_PER_WORD 4u           /* 24-bit instr word carried as 4 B   */

#define DSP_FLASH_PAGE_INSTR     2048u        /* instruction words per erase page   */
#define DSP_FLASH_ROW_INSTR      32u          /* instruction words per program row  */
#define DSP_FLASH_PAGE_BYTES     (DSP_FLASH_PAGE_INSTR * DSP_FLASH_BYTES_PER_WORD)
#define DSP_FLASH_ROW_BYTES      (DSP_FLASH_ROW_INSTR  * DSP_FLASH_BYTES_PER_WORD)

/* Per-part total program-flash size (instruction words), selected by the part
 * define the build passes. 256K / 512K parts. (0x801000 window length per gld:
 * 0x3F000 words for 256K, 0x7F000 for 512K — used for the host's byte view.) */
#if   defined(__dsPIC33AK512MC206__) || defined(__dsPIC33AK512MC506__) || \
      defined(__dsPIC33AK512MPS206__) || defined(__dsPIC33AK512MPS506__) || \
      defined(__dsPIC33AK512MC205__) || defined(__dsPIC33AK512MC505__) || \
      defined(__dsPIC33AK512MPS205__) || defined(__dsPIC33AK512MPS505__)
#  define DSP_FLASH_INSTR_WORDS  0x0007F000u
#elif defined(__dsPIC33AK256MC206__) || defined(__dsPIC33AK256MC506__) || \
      defined(__dsPIC33AK256MPS206__) || defined(__dsPIC33AK256MPS506__) || \
      defined(__dsPIC33AK256MC205__) || defined(__dsPIC33AK256MC505__) || \
      defined(__dsPIC33AK256MPS205__) || defined(__dsPIC33AK256MPS505__)
#  define DSP_FLASH_INSTR_WORDS  0x0003F000u
#elif defined(__dsPIC33AK128MC106__)
#  define DSP_FLASH_INSTR_WORDS  0x0001F000u  /* 128K member (TQFP/QFN-64-6) */
#elif defined(__dsPIC33AK64MC106__)
#  define DSP_FLASH_INSTR_WORDS  0x0000F000u  /* 64K member  (TQFP/QFN-64-6) */
#elif defined(__dsPIC33AK32MC106__)
#  define DSP_FLASH_INSTR_WORDS  0x00007000u  /* 32K member  (TQFP/QFN-64-6) */
#else
#  define DSP_FLASH_INSTR_WORDS  0x0007F000u  /* default: 512K member */
#endif

/* NVMCON.NVMOP[3:0] operation selectors (dsPIC33A). Values are datasheet-plausible
 * and used only when the open-coded driver path runs (no <xc.h> intrinsics). */
#define DSP_NVMOP_WRROW   0x0002u   /* program one row (RAM-sourced via NVMSRCADR)  */
#define DSP_NVMOP_WRQUAD  0x0001u   /* program one quad-word (via NVMDATA0..3)      */
#define DSP_NVMOP_ERPAGE  0x0003u   /* erase one page                              */

#if defined(BL_XC_DSC)
/* Canonical device header: supplies NVMCON(bits), NVMADR, NVMDATA0..3, NVMSRCADR,
 * U1CON/U1STAT/U1BRG/U1RXB/U1TXB, TRISx/LATx/PORTx, register-accurate. We bridge
 * the driver's DSP_* accessors onto the real <xc.h> SFR symbols so the SAME driver
 * source compiles on both paths (toolchain and toolchain-less). */
#  include <xc.h>

#  define DSP_NVMCON        NVMCON
#  define DSP_NVMADR        NVMADR
#  define DSP_NVMDATA0      NVMDATA0
#  define DSP_NVMDATA1      NVMDATA1
#  define DSP_NVMDATA2      NVMDATA2
#  define DSP_NVMDATA3      NVMDATA3
#  define DSP_NVMSRCADR     NVMSRCADR
#  define DSP_NVMCON_WR     (1u << 15)
#  define DSP_NVMCON_WREN   (1u << 14)
#  define DSP_NVMCON_WRERR  (1u << 13)
#  define DSP_NVMCON_LOCK   (1u << 7)

#  define DSP_U1CON         U1CON
#  define DSP_U1STAT        U1STAT
#  define DSP_U1BRG         U1BRG
#  define DSP_U1RXB         U1RXB
#  define DSP_U1TXB         U1TXB
#  define DSP_U1CON_ON      (1u << 15)
#  define DSP_U1CON_TXEN    (1u << 5)
#  define DSP_U1CON_RXEN    (1u << 4)
#  define DSP_U1STAT_TXMTIF (1u << 7)
#  define DSP_U1STAT_RXBE   (1u << 17)
#  define DSP_U1STAT_TXBF   (1u << 20)

#  define DSP_TRISA         TRISA
#  define DSP_LATA          LATA
#  define DSP_PORTA         PORTA

#else
/* ------------------------------------------------------------- FALLBACK MAP ---
 * Minimal hand SFR map (no toolchain). 32-bit SFRs in near data space; addresses
 * are placeholders so the C parses — replaced by <xc.h> on a real build. */
#define DSP_SFR32(addr)   (*(volatile uint32_t *)(uintptr_t)(addr))

/* NVM controller */
#define DSP_NVMCON        DSP_SFR32(0x0720)
#define DSP_NVMADR        DSP_SFR32(0x0724)
#define DSP_NVMDATA0      DSP_SFR32(0x0728)
#define DSP_NVMDATA1      DSP_SFR32(0x072C)
#define DSP_NVMDATA2      DSP_SFR32(0x0730)
#define DSP_NVMDATA3      DSP_SFR32(0x0734)
#define DSP_NVMSRCADR     DSP_SFR32(0x0738)
/* NVMCON bits (per device header tagNVMCONBITS) */
#define DSP_NVMCON_WR     (1u << 15)
#define DSP_NVMCON_WREN   (1u << 14)
#define DSP_NVMCON_WRERR  (1u << 13)
#define DSP_NVMCON_LOCK   (1u << 7)

/* UART1 (new block) */
#define DSP_U1CON         DSP_SFR32(0x0500)
#define DSP_U1STAT        DSP_SFR32(0x0504)
#define DSP_U1BRG         DSP_SFR32(0x0508)
#define DSP_U1RXB         DSP_SFR32(0x050C)
#define DSP_U1TXB         DSP_SFR32(0x0510)
/* U1CON bits */
#define DSP_U1CON_ON      (1u << 15)
#define DSP_U1CON_TXEN    (1u << 5)
#define DSP_U1CON_RXEN    (1u << 4)
/* U1STAT bits */
#define DSP_U1STAT_TXMTIF (1u << 7)   /* TX shift register empty                   */
#define DSP_U1STAT_RXBE   (1u << 17)  /* RX buffer empty                           */
#define DSP_U1STAT_TXBF   (1u << 20)  /* TX buffer full                            */

/* PORTA used for status LED in default config */
#define DSP_TRISA         DSP_SFR32(0x0100)
#define DSP_LATA          DSP_SFR32(0x0108)
#define DSP_PORTA         DSP_SFR32(0x0104)

#endif /* BL_XC_DSC */
#endif /* DSPIC33AK_REGS_H */

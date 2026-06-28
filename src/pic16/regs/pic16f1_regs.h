/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file pic16f1_regs.h
 * \brief Microchip PIC16F1xxxx (enhanced mid-range, 8-bit, 14-bit program word)
 *        SFR definitions shared by every PIC16F1 bootloader target.
 *
 * When XC8 is available the build passes `-DBL_XC8` and this header defers to the
 * canonical `#include <xc.h>` (register-accurate; `-mcpu` + `-mdfp` select the exact
 * SFR set). Without XC8 the minimal hand placeholder below is used (addresses taken
 * from the PIC16F18446 datasheet — UNVERIFIED for the other sub-families; the no-XC8
 * path is never built — see scripts/build_xc_pic16.sh).
 *
 * Bit-mask constants and flash geometry are OUR OWN names (e.g. NVMCON1_WR), distinct
 * from XC8's `NVMCON1bits`/`_NVMCON1_WR_MASK`, so they are defined in BOTH paths — the
 * drivers use `NVMCON1 |= NVMCON1_WR`, where `NVMCON1` is either our address alias or
 * the xc.h SFR lvalue.
 *
 * PIC16F1 core: 8-bit Harvard, program flash reached through the NVM controller —
 * NVMADRH:NVMADRL (15-bit word address), NVMDATH:NVMDATL (14-bit word), NVMCON1
 * (RD/WR/WREN/FREE/LWLO/NVMREGS) + NVMCON2 with the 0x55/0xAA unlock. Row geometry is
 * 32 words: erase one 32-word row, then load 32 write latches (LWLO=1) and pulse WR.
 *
 * Two SFRs genuinely diverge between sub-families and are routed by the per-part
 * define passed on the command line (-D__PIC16Fxxxxx__):
 *   1. the PIR register that carries RC1IF/TX1IF (PIR1 / PIR3 / PIR4);
 *   2. the PPS *output source code* for the EUSART TX1 pin (datasheet "ppsval").
 * Everything else (NVM engine, EUSART RC1STA/TX1STA/SP1BRGL/BAUD1CON naming, ports,
 * PPS input register RX1PPS) is uniform across the wired parts.
 */
#ifndef PIC16F1_REGS_H
#define PIC16F1_REGS_H

#include <stdint.h>

/* --- Flash geometry: word-addressed core; the bootloader works in BYTE addresses
 *     (Intel-hex convention: 2 bytes per 14-bit word). 32-word row = 64 bytes. ----- */
#define PIC16_FLASH_BASE        0x000000u      /* program-memory origin (bytes) */
#define PIC16_ERASE_ROW         64u            /* 32-word erase row  = 64 bytes  */
#define PIC16_WRITE_BLOCK       64u            /* 32-word write latch= 64 bytes  */
#define PIC16_WORDS_PER_ROW     32u

/* --- EUSART bit masks (our names; standard enhanced-mid-range EUSART) ------------- */
/* TX1STA */
#define TXSTA_TXEN        (1u << 5)
#define TXSTA_SYNC        (1u << 4)
#define TXSTA_BRGH        (1u << 2)
#define TXSTA_TRMT        (1u << 1)
/* RC1STA */
#define RCSTA_SPEN        (1u << 7)
#define RCSTA_CREN        (1u << 4)
#define RCSTA_FERR        (1u << 2)
#define RCSTA_OERR        (1u << 1)
/* BAUD1CON */
#define BAUDCON_BRG16     (1u << 3)

/* --- NVM controller bit masks (our names) ---------------------------------------- */
#define NVMCON1_RD        (1u << 0)
#define NVMCON1_WR        (1u << 1)
#define NVMCON1_WREN      (1u << 2)
#define NVMCON1_WRERR     (1u << 3)
#define NVMCON1_FREE      (1u << 4)
#define NVMCON1_LWLO      (1u << 5)
#define NVMCON1_NVMREGS   (1u << 6)

/* --- Per-part routing: UART interrupt-flag register + TX1 PPS output source ------- */
/* The RC1IF/TX1IF live in different PIR registers per sub-family, and the PPS output
 * code that drives the TX1 pin differs per part (verified from the DFP .PIC EDC
 * VirtualPin ppsval). Keyed on the command-line part define. */
#if   defined(__PIC16F18446__)
#  define PIC16_UART_PIR     PIR3
#  define PIC16_UART_RCIF    0x20u
#  define PIC16_UART_TXIF    0x10u
#  define PIC16_UART_TX1_SRC 0x0Fu   /* RC6PPS <- TX1 (EDC ppsval) */
#elif defined(__PIC16F13145__) || defined(__PIC16F17146__) || defined(__PIC16F18176__)
#  define PIC16_UART_PIR     PIR4
#  define PIC16_UART_RCIF    0x80u
#  define PIC16_UART_TXIF    0x40u
#  define PIC16_UART_TX1_SRC 0x13u   /* RC6PPS <- TX1 (EDC ppsval) */
#elif defined(__PIC16F15244__)
#  define PIC16_UART_PIR     PIR1
#  define PIC16_UART_RCIF    0x10u
#  define PIC16_UART_TXIF    0x08u
#  define PIC16_UART_TX1_SRC 0x05u   /* RC6PPS <- TX1 (EDC ppsval) */
#elif defined(__PIC16F19176__) || defined(__PIC16LF19176__)
#  define PIC16_UART_PIR     PIR3
#  define PIC16_UART_RCIF    0x20u
#  define PIC16_UART_TXIF    0x10u
#  define PIC16_UART_TX1_SRC 0x0Du   /* RC6PPS <- TX1 (EDC ppsval) */
#elif defined(__PIC16F1459__)
#  define PIC16_UART_PIR     PIR1
#  define PIC16_UART_RCIF    0x20u   /* PIR1.RCIF (bit5) */
#  define PIC16_UART_TXIF    0x10u   /* PIR1.TXIF (bit4) */
#  define PIC16_UART_TX1_SRC 0x00u   /* no PPS — fixed EUSART pins (config sets them) */
#  define PIC16_NVM_PMCON            /* older PIC16F1: self-program via PMCON, not NVMCON */
#  define PIC16_EUSART_NO1           /* single-EUSART: SFRs have no "1" suffix (RCREG…) */
#elif defined(__PIC16F1619__) || defined(__PIC16LF1619__)
#  define PIC16_UART_PIR     PIR1
#  define PIC16_UART_RCIF    0x20u   /* PIR1.RCIF (bit5) */
#  define PIC16_UART_TXIF    0x10u   /* PIR1.TXIF (bit4) */
#  define PIC16_UART_TX1_SRC 0x12u   /* RC6PPS <- TX (EDC ppsval, decimal 18 = 0x12) */
#  define PIC16_NVM_PMCON            /* self-program via PMCON, not NVMCON */
#  define PIC16_EUSART_RXPPS         /* RX PPS input reg is RXPPS, not RX1PPS */
#elif defined(__PIC16F1719__) || defined(__PIC16LF1719__)
#  define PIC16_UART_PIR     PIR1
#  define PIC16_UART_RCIF    0x20u   /* PIR1.RCIF (bit5) */
#  define PIC16_UART_TXIF    0x10u   /* PIR1.TXIF (bit4) */
#  define PIC16_UART_TX1_SRC 0x15u   /* RC6PPS <- TX (EDC ppsval 0x15) */
#  define PIC16_NVM_PMCON            /* self-program via PMCON, not NVMCON */
#  define PIC16_EUSART_RXPPS         /* RX PPS input reg is RXPPS, not RX1PPS */
#elif defined(__PIC12LF1840__) || defined(__PIC12F1840__)
#  define PIC16_UART_PIR     PIR1
#  define PIC16_UART_RCIF    0x20u   /* PIR1.RCIF (bit5) */
#  define PIC16_UART_TXIF    0x10u   /* PIR1.TXIF (bit4) */
#  define PIC16_UART_TX1_SRC 0x00u   /* no PPS — APFCON-selected fixed pins (config sets) */
#  define PIC16_NVM_EECON            /* oldest engine: EECON1/2 + EEADR/EEDAT, gated by EEPGD */
#  define PIC16_EUSART_NO1           /* single-EUSART: SFRs have no "1" suffix (RCREG…) */
#else
#  error "pic16f1_regs.h: unknown PIC16F1 part (define -D__PIC16F18446__ etc.)"
#endif

/* The oldest enhanced-mid-range flash controller (EECON1/2, e.g. PIC12F1840) shares a
 * data-EEPROM with program flash and gates which one is addressed via EECON1.EEPGD —
 * it MUST be 1 for self-programming. NVMCON/PMCON parts have no such bit. The flash
 * driver ORs this mask into every controller-setup write; it is 0 (a no-op) elsewhere. */
#ifndef NVMCON1_PGD
#  if defined(PIC16_NVM_EECON)
#    define NVMCON1_PGD   (1u << 7)   /* EECON1.EEPGD = 1 -> program memory */
#  else
#    define NVMCON1_PGD   0u
#  endif
#endif

#if defined(BL_XC8)
#  include <xc.h>
/* Older PIC16F1 sub-families name two SFR groups differently; alias them onto the
 * canonical names the drivers use, so driver_flash_pic16.c / driver_eusart_pic16.c
 * compile unchanged. (The bit positions are identical across the variants.) */
#  if defined(PIC16_NVM_PMCON)   /* self-program controller is PMCON1/2 + PMADR/PMDAT */
#    define NVMADRL  PMADRL
#    define NVMADRH  PMADRH
#    define NVMDATL  PMDATL
#    define NVMDATH  PMDATH
#    define NVMCON1  PMCON1
#    define NVMCON2  PMCON2
#  endif
#  if defined(PIC16_NVM_EECON)   /* oldest controller is EECON1/2 + EEADR/EEDAT */
#    define NVMADRL  EEADRL
#    define NVMADRH  EEADRH
#    define NVMDATL  EEDATL
#    define NVMDATH  EEDATH
#    define NVMCON1  EECON1
#    define NVMCON2  EECON2
#  endif
#  if defined(PIC16_EUSART_NO1)  /* single-EUSART parts: SFRs may lack the "1" suffix.
       Some (e.g. PIC12F1840) are hybrids — the baud SFRs keep the "1" (SP1BRGL/H) while
       the rest do not. The #ifndef guards alias only the names the device truly lacks,
       so a natively-present SFR is never redefined. */
#    ifndef RC1REG
#      define RC1REG   RCREG
#    endif
#    ifndef TX1REG
#      define TX1REG   TXREG
#    endif
#    ifndef RC1STA
#      define RC1STA   RCSTA
#    endif
#    ifndef TX1STA
#      define TX1STA   TXSTA
#    endif
#    ifndef SP1BRGL
#      define SP1BRGL  SPBRGL
#    endif
#    ifndef SP1BRGH
#      define SP1BRGH  SPBRGH
#    endif
#    ifndef BAUD1CON
#      define BAUD1CON BAUDCON
#    endif
#  endif
#  if defined(PIC16_EUSART_RXPPS) /* RX PPS input register is named RXPPS, not RX1PPS */
#    define RX1PPS   RXPPS
#  endif
#else  /* ---- minimal placeholder (no XC8): PIC16F18446 SFR address aliases -------- */

#define PIC16_SFR8(addr)   (*(volatile uint8_t *)(uintptr_t)(addr))

/* NVM / self-program controller. */
#define NVMADRL           PIC16_SFR8(0x81Au)
#define NVMADRH           PIC16_SFR8(0x81Bu)
#define NVMDATL           PIC16_SFR8(0x81Cu)
#define NVMDATH           PIC16_SFR8(0x81Du)
#define NVMCON1           PIC16_SFR8(0x81Eu)
#define NVMCON2           PIC16_SFR8(0x81Fu)
/* EUSART1. */
#define RC1REG            PIC16_SFR8(0x119u)
#define TX1REG            PIC16_SFR8(0x11Au)
#define SP1BRGL           PIC16_SFR8(0x11Bu)
#define SP1BRGH           PIC16_SFR8(0x11Cu)
#define RC1STA            PIC16_SFR8(0x11Du)
#define TX1STA            PIC16_SFR8(0x11Eu)
#define BAUD1CON          PIC16_SFR8(0x11Fu)
#define PIR1              PIC16_SFR8(0x70Du)
#define PIR3              PIC16_SFR8(0x70Fu)
#define PIR4              PIC16_SFR8(0x710u)
/* I/O ports + PPS (status LED + EUSART pins). */
#define TRISA             PIC16_SFR8(0x012u)
#define TRISC             PIC16_SFR8(0x014u)
#define LATA              PIC16_SFR8(0x018u)
#define LATC              PIC16_SFR8(0x01Au)
#define ANSELA            PIC16_SFR8(0x1F38u)
#define ANSELC            PIC16_SFR8(0x1F4Eu)
#define RX1PPS            PIC16_SFR8(0x1ECBu)
#define RC6PPS            PIC16_SFR8(0x1F26u)
#define PPSLOCK           PIC16_SFR8(0x1E8Fu)

#endif /* BL_XC8 */
#endif /* PIC16F1_REGS_H */

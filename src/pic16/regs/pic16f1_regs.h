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
#elif defined(__PIC16F1708__) || defined(__PIC16LF1708__) || \
      defined(__PIC16F1718__) || defined(__PIC16LF1718__)
/* PIC16F170x / PIC16F171x (e.g. 1708, 1718): 4-digit PMCON self-program engine; PPS
 * matrix present but RX input register is named RXPPS (not RX1PPS); EUSART keeps the
 * "1"-suffixed SFRs (RC1REG/TX1REG…). RC1IF/TX1IF (named RCIF/TXIF in the DFP) live in
 * PIR1; TX1/CK1 PPS output source = 0x14 (EDC VirtualPin ppsval, decimal 20). */
#  define PIC16_UART_PIR     PIR1
#  define PIC16_UART_RCIF    0x20u   /* PIR1.RCIF (bit5) */
#  define PIC16_UART_TXIF    0x10u   /* PIR1.TXIF (bit4) */
#  define PIC16_UART_TX1_SRC 0x14u   /* RC6PPS <- TX1 (EDC ppsval 0x14) */
#  define PIC16_NVM_PMCON            /* self-program via PMCON, not NVMCON */
#  define PIC16_EUSART_RXPPS         /* RX PPS input reg is RXPPS, not RX1PPS */
#elif defined(__PIC16F1768__) || defined(__PIC16LF1768__)
/* PIC16F176x (e.g. 1768): same 4-digit PMCON engine + RXPPS naming as 170x/171x, but
 * the TX1/CK1 PPS output source is 0x16 (EDC VirtualPin ppsval). RCIF/TXIF in PIR1. */
#  define PIC16_UART_PIR     PIR1
#  define PIC16_UART_RCIF    0x20u   /* PIR1.RCIF (bit5) */
#  define PIC16_UART_TXIF    0x10u   /* PIR1.TXIF (bit4) */
#  define PIC16_UART_TX1_SRC 0x16u   /* RC6PPS <- TX1 (EDC ppsval 0x16) */
#  define PIC16_NVM_PMCON            /* self-program via PMCON, not NVMCON */
#  define PIC16_EUSART_RXPPS         /* RX PPS input reg is RXPPS, not RX1PPS */
#elif defined(__PIC16F18326__) || defined(__PIC16LF18326__)
/* PIC16F183xx (e.g. 18326): 5-digit NVMCON self-program engine (default), but unlike
 * 18446 its RX PPS input register is named RXPPS (not RX1PPS) and it is a 20-pin part
 * with NO RC6/RC7 — config.h overrides BL_UART_PIN_SETUP to use RC4 (TX) / RC5 (RX).
 * RCIF/TXIF in PIR1; TX1/CK1 PPS output source = 0x14 (EDC ppsval, decimal 20). */
#  define PIC16_UART_PIR     PIR1
#  define PIC16_UART_RCIF    0x20u   /* PIR1.RCIF (bit5) */
#  define PIC16_UART_TXIF    0x10u   /* PIR1.TXIF (bit4) */
#  define PIC16_UART_TX1_SRC 0x14u   /* RCxPPS <- TX1 (EDC ppsval 0x14) */
#  define PIC16_EUSART_RXPPS         /* RX PPS input reg is RXPPS, not RX1PPS */
#elif defined(__PIC16F18444__) || defined(__PIC16LF18444__)
/* PIC16F184xx (e.g. 18444): sibling of the already-wired 18446 — 5-digit NVMCON engine,
 * RX1PPS input naming, RC1IF/TX1IF in PIR3. The TX1/CK1 PPS output source is 0x0F. */
#  define PIC16_UART_PIR     PIR3
#  define PIC16_UART_RCIF    0x20u   /* PIR3.RC1IF (bit5) */
#  define PIC16_UART_TXIF    0x10u   /* PIR3.TX1IF (bit4) */
#  define PIC16_UART_TX1_SRC 0x0Fu   /* RC6PPS <- TX1 (EDC ppsval 0x0F) */
#elif defined(__PIC16F18877__) || defined(__PIC16LF18877__)
/* PIC16F188xx (e.g. 18877): 5-digit NVMCON engine, RC1IF/TX1IF (named RCIF/TXIF in the
 * DFP) in PIR3. NOTE: this part names the RX PPS input register RXPPS (not RX1PPS) —
 * routed via PIC16_EUSART_RXPPS. TX1/CK1 PPS output source = 0x10. */
#  define PIC16_UART_PIR     PIR3
#  define PIC16_UART_RCIF    0x20u   /* PIR3.RCIF (bit5) */
#  define PIC16_UART_TXIF    0x10u   /* PIR3.TXIF (bit4) */
#  define PIC16_UART_TX1_SRC 0x10u   /* RC6PPS <- TX1 (EDC ppsval 0x10) */
#  define PIC16_EUSART_RXPPS         /* RX PPS input reg is RXPPS, not RX1PPS */
#elif defined(__PIC16F19195__) || defined(__PIC16LF19195__) || \
      defined(__PIC16F19196__) || defined(__PIC16LF19196__) || \
      defined(__PIC16F19197__) || defined(__PIC16LF19197__)
/* PIC16F191xx (e.g. 19195/19196/19197): siblings of the already-wired 19176 — 5-digit
 * NVMCON engine, RX1PPS input naming, RC1IF/TX1IF in PIR3, EUSART "1"-suffixed SFRs
 * (verified from each DFP .PIC). 64-pin parts with NO ANSELC (PORTC digital-only); the
 * per-part config.h routes TX=RC6/RX=RC7 via PPS without touching ANSELC. Family-wide
 * TX1/CK1 PPS output source = 0x0D. Flash: 19195=8 KW, 19196=16 KW, 19197=32 KW. */
#  define PIC16_UART_PIR     PIR3
#  define PIC16_UART_RCIF    0x20u   /* PIR3.RC1IF (bit5) */
#  define PIC16_UART_TXIF    0x10u   /* PIR3.TX1IF (bit4) */
#  define PIC16_UART_TX1_SRC 0x0Du   /* RC6PPS <- TX1 (EDC ppsval 0x0D) */
#elif defined(__PIC12LF1840__) || defined(__PIC12F1840__)
#  define PIC16_UART_PIR     PIR1
#  define PIC16_UART_RCIF    0x20u   /* PIR1.RCIF (bit5) */
#  define PIC16_UART_TXIF    0x10u   /* PIR1.TXIF (bit4) */
#  define PIC16_UART_TX1_SRC 0x00u   /* no PPS — APFCON-selected fixed pins (config sets) */
#  define PIC16_NVM_EECON            /* oldest engine: EECON1/2 + EEADR/EEDAT, gated by EEPGD */
#  define PIC16_EUSART_NO1           /* single-EUSART: SFRs have no "1" suffix (RCREG…) */
#elif defined(__PIC16F1938__) || defined(__PIC16F1939__)
/* PIC16F193x (e.g. 1938/1939): classic enhanced-midrange — EECON1/2 self-program engine
 * (EEPGD gates program vs data EEPROM), single EUSART named WITHOUT the "1" suffix
 * (RCREG/RCSTA/TXSTA/BAUDCON; baud SFRs keep "1": SP1BRGL/H), RC1IF/TX1IF (named
 * RCIF/TXIF) in PIR1, and NO PPS matrix — EUSART sits on the APFCON-default fixed pins
 * RC6(TX/CK)/RC7(RX/DT). PORTC has no ANSELC; config.h sets only TRISC. (DFP-verified.) */
#  define PIC16_UART_PIR     PIR1
#  define PIC16_UART_RCIF    0x20u   /* PIR1.RCIF (bit5) */
#  define PIC16_UART_TXIF    0x10u   /* PIR1.TXIF (bit4) */
#  define PIC16_UART_TX1_SRC 0x00u   /* no PPS — APFCON-selected fixed pins (config sets) */
#  define PIC16_NVM_EECON            /* classic engine: EECON1/2 + EEADR/EEDAT, gated by EEPGD */
#  define PIC16_EUSART_NO1           /* single-EUSART: RCREG/RCSTA/TXSTA have no "1" suffix */
#elif defined(__PIC16F1946__) || defined(__PIC16F1947__)
/* PIC16F194x (e.g. 1946/1947): LCD-equipped classic enhanced-midrange — EECON1/2
 * self-program engine, but unlike the 193x it carries the "1"-suffixed EUSART SFRs
 * natively (RC1STA/TX1STA/RC1REG/TX1REG/BAUD1CON/SP1BRGL) so no NO1 aliasing is needed.
 * RC1IF/TX1IF in PIR1, NO PPS matrix — EUSART on APFCON-default RC6(TX)/RC7(RX); PORTC has
 * no ANSELC, config.h sets only TRISC. Flash: 1946=8 KW, 1947=16 KW. (DFP-verified.) */
#  define PIC16_UART_PIR     PIR1
#  define PIC16_UART_RCIF    0x20u   /* PIR1.RC1IF (bit5) */
#  define PIC16_UART_TXIF    0x10u   /* PIR1.TX1IF (bit4) */
#  define PIC16_UART_TX1_SRC 0x00u   /* no PPS — APFCON-selected fixed pins (config sets) */
#  define PIC16_NVM_EECON            /* classic engine: EECON1/2 + EEADR/EEDAT, gated by EEPGD */
/* ===== Bulk-added PIC16F1 parts (per-part flags derived from each DFP .PIC EDC:
 *       engine PMCON/NVMCON, EUSART "1"-suffix, RX-input PPS reg name, PIR+bit,
 *       TX1/CK1 ppsval). Pin routing (RC6/RC7 default vs RC4/RC5 / RA4/RA5 /
 *       fixed no-PPS pins) is handled per part in config/targets/<part>/config.h. */
#elif defined(__PIC16F1454__) || \
      defined(__PIC16F1455__) || \
      defined(__PIC16F1509__) || \
      defined(__PIC16F1516__) || \
      defined(__PIC16F1517__)
#  define PIC16_UART_PIR     PIR1
#  define PIC16_UART_RCIF    0x20u
#  define PIC16_UART_TXIF    0x10u
#  define PIC16_UART_TX1_SRC 0x00u   /* TX1/CK1 PPS output source (EDC ppsval) */
#  define PIC16_NVM_PMCON            /* 4-digit PIC16F1: self-program via PMCON, not NVMCON */
#  define PIC16_EUSART_NO1           /* single-EUSART: SFRs have no "1" suffix (RCREG…) */
#elif defined(__PIC16F1526__) || \
      defined(__PIC16F1527__)
#  define PIC16_UART_PIR     PIR1
#  define PIC16_UART_RCIF    0x20u
#  define PIC16_UART_TXIF    0x10u
#  define PIC16_UART_TX1_SRC 0x00u   /* TX1/CK1 PPS output source (EDC ppsval) */
#  define PIC16_NVM_PMCON            /* 4-digit PIC16F1: self-program via PMCON, not NVMCON */
#elif defined(__PIC16F15214__) || \
      defined(__PIC16F15224__)
#  define PIC16_UART_PIR     PIR1
#  define PIC16_UART_RCIF    0x10u
#  define PIC16_UART_TXIF    0x08u
#  define PIC16_UART_TX1_SRC 0x05u   /* TX1/CK1 PPS output source (EDC ppsval) */
#elif defined(__PIC16F15324__) || \
      defined(__PIC16F15344__) || \
      defined(__PIC16F15345__) || \
      defined(__PIC16F15354__) || \
      defined(__PIC16F15355__)
#  define PIC16_UART_PIR     PIR3
#  define PIC16_UART_RCIF    0x20u
#  define PIC16_UART_TXIF    0x10u
#  define PIC16_UART_TX1_SRC 0x0Fu   /* TX1/CK1 PPS output source (EDC ppsval) */
#  define PIC16_EUSART_RXDTPPS       /* RX PPS input reg is RX1DTPPS (152xx newer), not RX1PPS */
#elif defined(__PIC16F1574__) || \
      defined(__PIC16F1575__)
#  define PIC16_UART_PIR     PIR1
#  define PIC16_UART_RCIF    0x20u
#  define PIC16_UART_TXIF    0x10u
#  define PIC16_UART_TX1_SRC 0x09u   /* TX1/CK1 PPS output source (EDC ppsval) */
#  define PIC16_NVM_PMCON            /* 4-digit PIC16F1: self-program via PMCON, not NVMCON */
#  define PIC16_EUSART_NO1           /* single-EUSART: SFRs have no "1" suffix (RCREG…) */
#  define PIC16_EUSART_RXPPS         /* RX PPS input reg is RXPPS, not RX1PPS */
#elif defined(__PIC16F1614__)
#  define PIC16_UART_PIR     PIR1
#  define PIC16_UART_RCIF    0x20u
#  define PIC16_UART_TXIF    0x10u
#  define PIC16_UART_TX1_SRC 0x06u   /* TX1/CK1 PPS output source (EDC ppsval) */
#  define PIC16_NVM_PMCON            /* 4-digit PIC16F1: self-program via PMCON, not NVMCON */
#  define PIC16_EUSART_RXPPS         /* RX PPS input reg is RXPPS, not RX1PPS */
#elif defined(__PIC16F1615__)
#  define PIC16_UART_PIR     PIR1
#  define PIC16_UART_RCIF    0x20u
#  define PIC16_UART_TXIF    0x10u
#  define PIC16_UART_TX1_SRC 0x12u   /* TX1/CK1 PPS output source (EDC ppsval) */
#  define PIC16_NVM_PMCON            /* 4-digit PIC16F1: self-program via PMCON, not NVMCON */
#  define PIC16_EUSART_RXPPS         /* RX PPS input reg is RXPPS, not RX1PPS */
#elif defined(__PIC16F1704__) || \
      defined(__PIC16F1705__) || \
      defined(__PIC16F1709__) || \
      defined(__PIC16F1713__) || \
      defined(__PIC16F1717__)
#  define PIC16_UART_PIR     PIR1
#  define PIC16_UART_RCIF    0x20u
#  define PIC16_UART_TXIF    0x10u
#  define PIC16_UART_TX1_SRC 0x14u   /* TX1/CK1 PPS output source (EDC ppsval) */
#  define PIC16_NVM_PMCON            /* 4-digit PIC16F1: self-program via PMCON, not NVMCON */
#  define PIC16_EUSART_RXPPS         /* RX PPS input reg is RXPPS, not RX1PPS */
#elif defined(__PIC16F1764__) || \
      defined(__PIC16F1765__) || \
      defined(__PIC16F1769__)
#  define PIC16_UART_PIR     PIR1
#  define PIC16_UART_RCIF    0x20u
#  define PIC16_UART_TXIF    0x10u
#  define PIC16_UART_TX1_SRC 0x16u   /* TX1/CK1 PPS output source (EDC ppsval) */
#  define PIC16_NVM_PMCON            /* 4-digit PIC16F1: self-program via PMCON, not NVMCON */
#  define PIC16_EUSART_RXPPS         /* RX PPS input reg is RXPPS, not RX1PPS */
#elif defined(__PIC16F1773__) || \
      defined(__PIC16F1776__) || \
      defined(__PIC16F1777__)
#  define PIC16_UART_PIR     PIR1
#  define PIC16_UART_RCIF    0x20u
#  define PIC16_UART_TXIF    0x10u
#  define PIC16_UART_TX1_SRC 0x24u   /* TX1/CK1 PPS output source (EDC ppsval) */
#  define PIC16_NVM_PMCON            /* 4-digit PIC16F1: self-program via PMCON, not NVMCON */
#  define PIC16_EUSART_RXPPS         /* RX PPS input reg is RXPPS, not RX1PPS */
#elif defined(__PIC16F18324__) || \
      defined(__PIC16F18325__) || \
      defined(__PIC16F18344__) || \
      defined(__PIC16F18345__) || \
      defined(__PIC16F18346__)
#  define PIC16_UART_PIR     PIR1
#  define PIC16_UART_RCIF    0x20u
#  define PIC16_UART_TXIF    0x10u
#  define PIC16_UART_TX1_SRC 0x14u   /* TX1/CK1 PPS output source (EDC ppsval) */
#  define PIC16_EUSART_RXPPS         /* RX PPS input reg is RXPPS, not RX1PPS */
#elif defined(__PIC16F18424__) || \
      defined(__PIC16F18425__) || \
      defined(__PIC16F18445__)
#  define PIC16_UART_PIR     PIR3
#  define PIC16_UART_RCIF    0x20u
#  define PIC16_UART_TXIF    0x10u
#  define PIC16_UART_TX1_SRC 0x0Fu   /* TX1/CK1 PPS output source (EDC ppsval) */
#elif defined(__PIC16F18854__) || \
      defined(__PIC16F18855__) || \
      defined(__PIC16F18857__) || \
      defined(__PIC16F18875__) || \
      defined(__PIC16F18876__)
#  define PIC16_UART_PIR     PIR3
#  define PIC16_UART_RCIF    0x20u
#  define PIC16_UART_TXIF    0x10u
#  define PIC16_UART_TX1_SRC 0x10u   /* TX1/CK1 PPS output source (EDC ppsval) */
#  define PIC16_EUSART_RXPPS         /* RX PPS input reg is RXPPS, not RX1PPS */
#elif defined(__PIC16F19155__) || \
      defined(__PIC16F19156__) || \
      defined(__PIC16F19175__) || \
      defined(__PIC16F19185__) || \
      defined(__PIC16F19186__)
#  define PIC16_UART_PIR     PIR3
#  define PIC16_UART_RCIF    0x20u
#  define PIC16_UART_TXIF    0x10u
#  define PIC16_UART_TX1_SRC 0x0Du   /* TX1/CK1 PPS output source (EDC ppsval) */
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
#  if defined(PIC16_EUSART_RXDTPPS) /* newer 152xx: RX input register is named RX1DTPPS */
#    define RX1PPS   RX1DTPPS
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

/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file config.h
 *  \brief PIC16F1619 (Microchip PIC16F161x family, enhanced mid-range). REAL build
 *         target — XC8 v3.10 + PIC12-16F1xxx_DFP (see scripts/build_xc_pic16.sh).
 *
 *  Self-program through PMCON (not NVMCON); EUSART keeps the canonical "1"-suffixed
 *  SFRs (RC1REG/TX1REG…). It HAS a PPS matrix and RC6/RC7, but its RX PPS input register
 *  is named RXPPS (not RX1PPS) — pic16f1_regs.h aliases RX1PPS->RXPPS via
 *  PIC16_EUSART_RXPPS, so the default EUSART pin setup (TX=RC6, RX=RC7) applies as-is.
 *  TX1 PPS source for this part is 0x12 (EDC ppsval 18; see pic16f1_regs.h).
 *
 *  8 KW program flash (byte view 0x0000..0x3FFF). Reserve 2 KW for the bootloader.
 *  Addresses below are BYTE addresses (Intel-hex convention: 2 bytes per 14-bit word).
 */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H

#define BL_FLASH_SIZE    0x004000u   /* 8 KW * 2 bytes/word                        */
#define BL_APP_BASE      0x001000u   /* app start (after 2 KW bootloader), bytes   */
#define BL_REGION_SIZE   0x001000u   /* reserved bootloader region (2 KW)          */
#define BL_APP_ENTRY_ASM "0x0800"    /* app reset entry, WORD address (= base>>1)  */

/* Status LED — RA2 (sane default; adjust to the actual board pin). */
#define BL_LED_TRIS      TRISA
#define BL_LED_LAT       LATA
#define BL_LED_ANSEL     ANSELA
#define BL_LED_BIT       2u

#define BL_UART_FOSC     16000000u   /* HFINTOSC 16 MHz (assumed via CONFIG/OSCCON) */
#define BL_UART_BAUD     57600u

#endif /* BL_CONFIG_H */

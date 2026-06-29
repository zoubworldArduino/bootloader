/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file config.h
 *  \brief PIC16F18877 (Microchip PIC16F188xx family, enhanced mid-range). REAL build
 *         target — XC8 v3.10 + PIC16F1xxxx_DFP (see scripts/build_xc_pic16.sh).
 *
 *  5-digit NVMCON self-program engine, RC1IF/TX1IF in PIR3. NOTE: unlike 18446 this
 *  part names its RX PPS input register RXPPS (not RX1PPS) — pic16f1_regs.h aliases
 *  RX1PPS->RXPPS via PIC16_EUSART_RXPPS, so the default TX=RC6 / RX=RC7 pin setup
 *  applies unchanged. TX1 PPS output source = 0x10 (see pic16f1_regs.h).
 *
 *  32 KW program flash (byte view 0x0000..0xFFFF). Reserve 2 KW for the bootloader.
 *  Addresses below are BYTE addresses (Intel-hex convention: 2 bytes per 14-bit word).
 */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H

#define BL_FLASH_SIZE    0x010000u   /* 32 KW * 2 bytes/word                       */
#define BL_APP_BASE      0x001000u   /* app start (after 2 KW bootloader), bytes   */
#define BL_REGION_SIZE   0x001000u   /* reserved bootloader region (2 KW)          */
#define BL_APP_ENTRY_ASM "0x0800"    /* app reset entry, WORD address (= base>>1)  */

/* Status LED — RA2 (sane default; adjust to the actual board pin). */
#define BL_LED_TRIS      TRISA
#define BL_LED_LAT       LATA
#define BL_LED_ANSEL     ANSELA
#define BL_LED_BIT       2u

#define BL_UART_FOSC     32000000u   /* HFINTOSC 32 MHz (set via CONFIG/OSCFRQ)     */
#define BL_UART_BAUD     57600u

#endif /* BL_CONFIG_H */

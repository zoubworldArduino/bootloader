/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file config.h
 *  \brief PIC16F15244 (PIC16F152xx low-pin-count enhanced mid-range, EUSART, NVM).
 *         REAL build target — XC8 v3.10 + PIC16F1xxxx_DFP (scripts/build_xc_pic16.sh).
 *
 *  4 KW program flash (byte view 0x0000..0x1FFF). Reserve 1 KW for the bootloader.
 *  Addresses are BYTE addresses (2 bytes/word). TX1 PPS source 0x05 (pic16f1_regs.h).
 */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H

#define BL_FLASH_SIZE    0x002000u   /* 4 KW * 2 bytes/word                        */
#define BL_APP_BASE      0x000800u   /* app start (after 1 KW bootloader), bytes   */
#define BL_REGION_SIZE   0x000800u   /* reserved bootloader region (1 KW)          */
#define BL_APP_ENTRY_ASM "0x0400"    /* app reset entry, WORD address (= base>>1)  */

/* Status LED — RA2 (sane default; adjust to the actual board pin). */
#define BL_LED_TRIS      TRISA
#define BL_LED_LAT       LATA
#define BL_LED_ANSEL     ANSELA
#define BL_LED_BIT       2u

#define BL_UART_FOSC     32000000u   /* HFINTOSC 32 MHz (set via CONFIG/OSCFRQ)     */
#define BL_UART_BAUD     57600u

#endif /* BL_CONFIG_H */

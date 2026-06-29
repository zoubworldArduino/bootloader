/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file config.h
 *  \brief PIC16F18444 (Microchip PIC16F184xx family, enhanced mid-range). REAL build
 *         target — XC8 v3.10 + PIC16F1xxxx_DFP (see scripts/build_xc_pic16.sh).
 *
 *  Sibling of the already-wired 18446: 5-digit NVMCON self-program engine, standard
 *  RX1PPS input naming, RC1IF/TX1IF in PIR3. Default TX=RC6 / RX=RC7 PPS pin setup
 *  applies. TX1 PPS output source for this part is 0x0F (see pic16f1_regs.h).
 *
 *  4 KW program flash (byte view 0x0000..0x1FFF). blhex (~3837 words) nearly fills the
 *  device — little/no room for an app. Addresses are BYTE addresses (2 bytes per word).
 */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H

#define BL_FLASH_SIZE    0x002000u   /* 4 KW * 2 bytes/word                        */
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

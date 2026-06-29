/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file config.h
 *  \brief PIC16F1574 (4-digit PMCON engine). REAL build target — XC8 v3.10 + PIC12-16F1xxx_DFP
 *         (see scripts/build_xc_pic16.sh). 4KW program flash.
 *
 *  No RC6/RC7: EUSART on RC4 (TX) / RC5 (RX) via PPS (BL_UART_PIN_SETUP override).
 *  Addresses are BYTE addresses (Intel-hex: 2 bytes per 14-bit word).
 */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H

#define BL_FLASH_SIZE    0x002000u   /* 4 KW * 2 bytes/word */
#define BL_APP_BASE      0x000800u   /* app start (after bootloader region), bytes */
#define BL_REGION_SIZE   0x000800u   /* reserved bootloader region */
#define BL_APP_ENTRY_ASM "0x0400"    /* app reset entry, WORD address (= base>>1) */

/* Status LED — RA2 (sane default; adjust to the actual board pin). */
#define BL_LED_TRIS      TRISA
#define BL_LED_LAT       LATA
#define BL_LED_ANSEL     ANSELA
#define BL_LED_BIT       2u

/* No RC6/RC7: EUSART on RC4 (TX out) / RC5 (RX in) via PPS.
 * RX1PPS (input) selects RC5 = 0x15 (portC=2 -> 2<<3|5); RC4PPS <- TX1 source. */
#define BL_UART_PIN_SETUP() do {                          \
       ANSELC &= (uint8_t)~((1u << 4) | (1u << 5));       \
       TRISC  |= (uint8_t)(1u << 5);   /* RC5 = RX in  */ \
       TRISC  &= (uint8_t)~(1u << 4);  /* RC4 = TX out */ \
       RX1PPS  = 0x15u;                /* RC5 -> RX1   */ \
       RC4PPS  = PIC16_UART_TX1_SRC;   /* RC4 <- TX1   */ \
   } while (0)

#define BL_UART_FOSC     32000000u   /* HFINTOSC 32 MHz */
#define BL_UART_BAUD     57600u

#endif /* BL_CONFIG_H */

/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file config.h
 *  \brief PIC16F15214 (5-digit NVMCON engine). REAL build target — XC8 v3.10 + PIC16F1xxxx_DFP
 *         (see scripts/build_xc_pic16.sh). 4KW program flash.
 *
 *  Low-pin (portA only): EUSART on RA4 (TX) / RA5 (RX) via PPS (override).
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

/* Low-pin part (portA only): EUSART on RA4 (TX out) / RA5 (RX in) via PPS.
 * RX1PPS (input) selects RA5 = 0x05 (portA=0 -> 0<<3|5); RA4PPS <- TX1 source. */
#define BL_UART_PIN_SETUP() do {                          \
       ANSELA &= (uint8_t)~((1u << 4) | (1u << 5));       \
       TRISA  |= (uint8_t)(1u << 5);   /* RA5 = RX in  */ \
       TRISA  &= (uint8_t)~(1u << 4);  /* RA4 = TX out */ \
       RX1PPS  = 0x05u;                /* RA5 -> RX1   */ \
       RA4PPS  = PIC16_UART_TX1_SRC;   /* RA4 <- TX1   */ \
   } while (0)

#define BL_UART_FOSC     32000000u   /* HFINTOSC 32 MHz */
#define BL_UART_BAUD     57600u

#endif /* BL_CONFIG_H */

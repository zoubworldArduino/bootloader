/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file config.h
 *  \brief PIC16F1509 (4-digit PMCON engine). REAL build target — XC8 v3.10 + PIC12-16F1xxx_DFP
 *         (see scripts/build_xc_pic16.sh). 8KW program flash.
 *
 *  No PPS matrix: EUSART hard-wired on RB7 (TX) / RB5 (RX) (override sets TRIS/ANSEL).
 *  Addresses are BYTE addresses (Intel-hex: 2 bytes per 14-bit word).
 */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H

#define BL_FLASH_SIZE    0x004000u   /* 8 KW * 2 bytes/word */
#define BL_APP_BASE      0x001000u   /* app start (after bootloader region), bytes */
#define BL_REGION_SIZE   0x001000u   /* reserved bootloader region */
#define BL_APP_ENTRY_ASM "0x0800"    /* app reset entry, WORD address (= base>>1) */

/* Status LED — RA2 (sane default; adjust to the actual board pin). */
#define BL_LED_TRIS      TRISA
#define BL_LED_LAT       LATA
#define BL_LED_ANSEL     ANSELA
#define BL_LED_BIT       2u

/* No PPS: EUSART hard-wired on RB7 (TX out) / RB5 (RX in). */
#define BL_UART_PIN_SETUP() do {                          \
       ANSELB &= (uint8_t)~((1u << 5) | (1u << 7));       \
       TRISB  |= (uint8_t)(1u << 5);   /* RB5 = RX in  */ \
       TRISB  &= (uint8_t)~(1u << 7);  /* RB7 = TX out */ \
   } while (0)

#define BL_UART_FOSC     32000000u   /* HFINTOSC 32 MHz */
#define BL_UART_BAUD     57600u

#endif /* BL_CONFIG_H */

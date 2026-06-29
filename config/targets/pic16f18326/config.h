/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file config.h
 *  \brief PIC16F18326 (Microchip PIC16F183xx family, enhanced mid-range). REAL build
 *         target — XC8 v3.10 + PIC16F1xxxx_DFP (see scripts/build_xc_pic16.sh).
 *
 *  5-digit NVMCON self-program engine (default), but two divergences vs 18446:
 *    - RX PPS input register is named RXPPS (aliased RX1PPS->RXPPS via PIC16_EUSART_RXPPS);
 *    - this is a 20-pin part with NO RC6/RC7 pins (and no RC6PPS/RC7PPS SFRs), so the
 *      default TX=RC6 / RX=RC7 pin setup would not even compile. We override
 *      BL_UART_PIN_SETUP to use TX=RC4, RX=RC5 (both present). TX1 PPS source = 0x14;
 *      RXPPS is loaded with RC5's pin code (0x15 = portC<<3 | 5).
 *
 *  16 KW program flash (byte view 0x0000..0x7FFF). Reserve 2 KW for the bootloader.
 *  Addresses below are BYTE addresses (Intel-hex convention: 2 bytes per 14-bit word).
 */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H

#define BL_FLASH_SIZE    0x008000u   /* 16 KW * 2 bytes/word                       */
#define BL_APP_BASE      0x001000u   /* app start (after 2 KW bootloader), bytes   */
#define BL_REGION_SIZE   0x001000u   /* reserved bootloader region (2 KW)          */
#define BL_APP_ENTRY_ASM "0x0800"    /* app reset entry, WORD address (= base>>1)  */

/* Status LED — RA2 (sane default; adjust to the actual board pin). */
#define BL_LED_TRIS      TRISA
#define BL_LED_LAT       LATA
#define BL_LED_ANSEL     ANSELA
#define BL_LED_BIT       2u

/* No RC6/RC7 on this 20-pin part: EUSART on RC4 (TX out) / RC5 (RX in), routed via PPS.
 * RXPPS (aliased RX1PPS) selects RC5 = 0x15 (portC=2 -> 2<<3 | 5); RC4PPS <- TX1 src. */
#define BL_UART_PIN_SETUP() do {                          \
       ANSELC &= (uint8_t)~((1u << 4) | (1u << 5));       \
       TRISC  |= (uint8_t)(1u << 5);   /* RC5 = RX in  */ \
       TRISC  &= (uint8_t)~(1u << 4);  /* RC4 = TX out */ \
       RX1PPS  = 0x15u;                /* RC5 -> RX1   */ \
       RC4PPS  = PIC16_UART_TX1_SRC;   /* RC4 <- TX1   */ \
   } while (0)

#define BL_UART_FOSC     32000000u   /* HFINTOSC 32 MHz (set via CONFIG/OSCFRQ)     */
#define BL_UART_BAUD     57600u

#endif /* BL_CONFIG_H */

/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file config.h
 *  \brief PIC16F19197 (Microchip PIC16F191xx family, enhanced mid-range). REAL build
 *         target — XC8 v3.10 + PIC16F1xxxx_DFP (see scripts/build_xc_pic16.sh).
 *
 *  Sibling of the already-wired 19176: 5-digit NVMCON self-program engine, standard
 *  RX1PPS input naming, RC1IF/TX1IF in PIR3. EUSART on RC6 (TX) / RC7 (RX) via PPS.
 *  Unlike 19176, this 64-pin part has NO ANSELC register (PORTC is digital-only), so it
 *  overrides BL_UART_PIN_SETUP to drop the ANSELC clear. TX1 PPS output source = 0x0D.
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

/* No ANSELC on this part (PORTC is digital-only): default setup's ANSELC clear would
 * not compile, so route TX=RC6 / RX=RC7 through PPS without touching any ANSEL. */
#define BL_UART_PIN_SETUP() do {                          \
       TRISC  |= (uint8_t)(1u << 7);   /* RC7 = RX in  */ \
       TRISC  &= (uint8_t)~(1u << 6);  /* RC6 = TX out */ \
       RX1PPS  = 0x17u;                /* RC7 -> RX1   */ \
       RC6PPS  = PIC16_UART_TX1_SRC;   /* RC6 <- TX1   */ \
   } while (0)

#define BL_UART_FOSC     32000000u   /* HFINTOSC 32 MHz (set via CONFIG/OSCFRQ)     */
#define BL_UART_BAUD     57600u

#endif /* BL_CONFIG_H */

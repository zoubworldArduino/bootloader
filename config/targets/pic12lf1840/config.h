/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file config.h
 *  \brief PIC12LF1840 (Microchip PIC12F1840, 8-pin enhanced mid-range). REAL build
 *         target — XC8 v3.10 + PIC12-16F1xxx_DFP (see scripts/build_xc_pic16.sh).
 *
 *  Smallest member of this port: 8-pin, PORTA-only (no PORTB/PORTC), 4 KW flash. It
 *  predates both NVMCON and PMCON: self-programming goes through the EECON1/EECON2 +
 *  EEADR/EEDAT controller, gated by EECON1.EEPGD (program flash vs data EEPROM) — the
 *  regs header selects this via PIC16_NVM_EECON and the flash driver ORs NVMCON1_PGD
 *  into every controller write. Single EUSART (no "1" suffix). NO PPS matrix: the
 *  EUSART pins are chosen through APFCON. With APFCON.TXCKSEL=0 / RXDTSEL=0 the EUSART
 *  sits on TX/CK = RA0, RX/DT = RA1 (POR default), which we make explicit below.
 *
 *  NOTE: this part is the tight fit of the family (~94% of its reserved region) — see
 *  the XC8 Memory Summary at build time; shrink BL_REGION_SIZE only if it overflows.
 *
 *  4 KW program flash (byte view 0x0000..0x1FFF). Reserve 2 KW for the bootloader.
 *  Addresses below are BYTE addresses (Intel-hex convention: 2 bytes per 14-bit word).
 */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H

#define BL_FLASH_SIZE    0x002000u   /* 4 KW * 2 bytes/word                        */
#define BL_APP_BASE      0x001000u   /* app start (after 2 KW bootloader), bytes   */
#define BL_REGION_SIZE   0x001000u   /* reserved bootloader region (2 KW)          */
#define BL_APP_ENTRY_ASM "0x0800"    /* app reset entry, WORD address (= base>>1)  */

/* Status LED — RA2 (8-pin part: PORTA only; RA2 = pin 5, free GPIO). */
#define BL_LED_TRIS      TRISA
#define BL_LED_LAT       LATA
#define BL_LED_ANSEL     ANSELA
#define BL_LED_BIT       2u

/* No PPS: pick the EUSART pins via APFCON. TXCKSEL=0 -> TX/CK on RA0, RXDTSEL=0 ->
 * RX/DT on RA1 (both analog-capable: clear ANSELA so they read/drive digital). */
#define BL_UART_PIN_SETUP() do {                                       \
       APFCON &= (uint8_t)~((1u << 2) | (1u << 7)); /* TX=RA0, RX=RA1 */\
       ANSELA &= (uint8_t)~((1u << 0) | (1u << 1));                    \
       TRISA  |= (uint8_t)(1u << 1);   /* RA1 = RX in  */              \
       TRISA  &= (uint8_t)~(1u << 0);  /* RA0 = TX out */              \
   } while (0)

#define BL_UART_FOSC     16000000u   /* HFINTOSC 16 MHz (assumed via CONFIG/OSCCON) */
#define BL_UART_BAUD     57600u

#endif /* BL_CONFIG_H */

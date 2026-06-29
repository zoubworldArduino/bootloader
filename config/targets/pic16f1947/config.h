/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file config.h
 *  \brief PIC16F1947 (Microchip PIC16F194x classic enhanced mid-range, LCD). REAL build
 *         target — XC8 v3.10 + PIC12-16F1xxx_DFP (see scripts/build_xc_pic16.sh).
 *
 *  Classic enhanced-midrange part: self-program through the EECON1/2 controller (EEPGD
 *  gates program vs data EEPROM). Unlike the 193x it carries the "1"-suffixed EUSART SFRs
 *  natively (RC1STA/TX1STA/SP1BRGL/BAUD1CON), so no NO1 aliasing is used. NO PPS matrix —
 *  the EUSART sits on the APFCON-default fixed pins RC6 (TX/CK) / RC7 (RX/DT). PORTC has
 *  no ANSELC, so the pin setup only sets TRISC directions. RC1IF/TX1IF in PIR1.
 *
 *  16 KW program flash (byte view 0x0000..0x7FFF). Reserve 2 KW for the bootloader.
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

/* No PPS, no ANSELC on this part: EUSART stays on the APFCON-default fixed pins
 * RC6 (TX/CK out) / RC7 (RX/DT in); only the TRIS directions need setting. */
#define BL_UART_PIN_SETUP() do {                          \
       TRISC  |= (uint8_t)(1u << 7);   /* RC7 = RX in  */ \
       TRISC  &= (uint8_t)~(1u << 6);  /* RC6 = TX out */ \
   } while (0)

#define BL_UART_FOSC     16000000u   /* HFINTOSC 16 MHz (classic part default)     */
#define BL_UART_BAUD     57600u

#endif /* BL_CONFIG_H */

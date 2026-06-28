/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file config.h
 *  \brief PIC16F1459 (Microchip PIC16F145x USB family, enhanced mid-range). REAL build
 *         target — XC8 v3.10 + PIC12-16F1xxx_DFP (see scripts/build_xc_pic16.sh).
 *
 *  This is an OLDER PIC16F1 part: self-program through PMCON (not NVMCON), single
 *  EUSART named without the "1" suffix, and NO PPS matrix — the EUSART sits on fixed
 *  pins (RX/DT = RB5, TX/CK = RB7 by reset default). The regs header aliases PMCON->NVM
 *  and RCREG->RC1REG etc.; this file overrides BL_UART_PIN_SETUP for the fixed pins.
 *
 *  8 KW program flash (byte view 0x0000..0x3FFF). Reserve 2 KW for the bootloader.
 */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H

#define BL_FLASH_SIZE    0x004000u   /* 8 KW * 2 bytes/word                        */
#define BL_APP_BASE      0x001000u   /* app start (after 2 KW bootloader), bytes   */
#define BL_REGION_SIZE   0x001000u   /* reserved bootloader region (2 KW)          */
#define BL_APP_ENTRY_ASM "0x0800"    /* app reset entry, WORD address (= base>>1)  */

/* Status LED — RC0 (sane default; adjust to the actual board pin). */
#define BL_LED_TRIS      TRISC
#define BL_LED_LAT       LATC
#define BL_LED_ANSEL     ANSELC
#define BL_LED_BIT       0u

/* EUSART on the reset-default fixed pins (no PPS): RX/DT = RB5 (in), TX/CK = RB7 (out). */
#define BL_UART_PIN_SETUP() do {                          \
       ANSELB &= (uint8_t)~((1u << 5) | (1u << 7));       \
       TRISB  |= (uint8_t)(1u << 5);   /* RB5 = RX in  */ \
       TRISB  &= (uint8_t)~(1u << 7);  /* RB7 = TX out */ \
   } while (0)

#define BL_UART_FOSC     48000000u   /* 48 MHz (USB part; HFINTOSC+3xPLL or ext)   */
#define BL_UART_BAUD     57600u

#endif /* BL_CONFIG_H */

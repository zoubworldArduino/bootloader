/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file config.h
 *  \brief PIC16LF19176 (Microchip PIC16F19xxx (low-voltage) enhanced mid-range, LCD family; EUSART1,
 *         NVMCON self-program, full PPS). REAL build target — XC8 v3.10 +
 *         PIC16F1xxxx_DFP (see scripts/build_xc_pic16.sh).
 *
 *  16 KW program flash (byte view 0x0000..0x7FFF). Reserve 2 KW (0x1000 bytes) for the
 *  bootloader; the application is relocated above it. Addresses below are BYTE addresses
 *  (Intel-hex convention: 2 bytes per 14-bit word); the flash driver halves them for the
 *  word-addressed NVMADR. TX1 PPS source for this part is 0x0D (see pic16f1_regs.h).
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

#define BL_UART_FOSC     32000000u   /* HFINTOSC 32 MHz (set via CONFIG/OSCFRQ)     */
#define BL_UART_BAUD     57600u

#endif /* BL_CONFIG_H */

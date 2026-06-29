/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file config.h \brief PIC24FJ128GA006 (PIC24F, Microchip 16-bit).
 *  Bootloader region is family-generic (same across every PIC24F/H/E sibling — the
 *  src/pic24 drivers/regs and this 8 KB region are identical; siblings differ only in
 *  total flash/RAM, pin count, and max instruction clock Fcy). Built REAL via
 *  scripts/build_xc_pic24.sh blhex 24FJ128GA006 (XC16 v2.10, gld p24FJ128GA006.gld).
 *
 *  Addresses are in the bootloader's *byte* view of program flash (4 bytes per 24-bit
 *  instruction word). PC=0 holds the reset GOTO; the IVT follows at PC=4; user code
 *  begins at PC=0x200. The bootloader occupies the low region; the application starts
 *  at BL_APP_BASE. A real XC16 build must place this bootloader low and reserve the app
 *  region in the gld.
 */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H
#define BL_APP_BASE      0x00002000u   /* app region start (byte view = PC 0x1000) */
#define BL_REGION_SIZE   0x00002000u   /* 8 KB reserved bootloader region (bytes)  */
#define BL_LED_BIT       0u            /* PORTD bit for status LED (TODO: board)   */
#define BL_UART_FCY      16000000u     /* instruction clock Fcy: 16 MIPS max (Fosc/2) (TODO: PLL) */
#define BL_UART_BAUD     57600u
#endif

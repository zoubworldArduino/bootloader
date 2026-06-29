/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file config.h \brief dsPIC33F "FJ" family (16-bit DSC, original dsPIC33F core).
 *  Shared by every FJ GP706/MC706 sibling — same core, drivers and bootloader region;
 *  siblings differ only in total flash/RAM + the GP(no motor)/MC(motor-control) split,
 *  which does not touch the bootloader path. DFP-derived geometry (XC16 v2.10 gld):
 *    33FJ64GP706/64MC706   : prog PC 0x000200-0x00AC00 (64 KB),  RAM 0x800-0x4800 (16 KB)
 *    33FJ128GP706/128MC706 : prog PC 0x000200-0x015800 (128 KB), RAM 0x800-0x4800 (16 KB)
 *  (No 33FJ256GP706 / 256MC706 part exists — the 256 KB pin-set is the 80-pin 710.)
 *  REAL builds via scripts/build_xc_dspic33f.sh blhex <PART>.
 *
 *  Addresses are in the bootloader's *byte* view of program flash (4 bytes per 24-bit
 *  instruction word). The bootloader occupies the low region (reset GOTO + IVT); the
 *  application starts at BL_APP_BASE.
 */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H
#define BL_APP_BASE      0x00002000u   /* app region start (byte view)            */
#define BL_REGION_SIZE   0x00002000u   /* 8 KB reserved bootloader region (bytes) */
#define BL_LED_BIT       0u            /* PORTB bit for status LED (TODO: board)  */
#define BL_UART_FCY      40000000u     /* instruction clock Fcy (33F max ~40 MHz) */
#define BL_UART_BAUD     57600u
#endif

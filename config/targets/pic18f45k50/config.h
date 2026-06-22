/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file config.h
 *  \brief PIC18F45K50 (Microchip 8-bit USB family, EUSART). REAL build target —
 *         compiled with XC8 v3.10 + the local PIC18F-K DFP (see
 *         scripts/build_xc_pic18.sh, toolchains.md).
 *
 *  The 45K50 is the DFP-present sibling of the 46K50 the port was first written for:
 *  same table-engine/EECON flash, same EUSART, same 32 KB program flash @ 0x0000.
 */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H

/* Bootloader at the bottom of flash; application relocated above it.
 * 32 KB program flash @ 0x0000; reserve 2 KB for the bootloader. */
#define BL_APP_BASE      0x000800u   /* application start (after 2 KB bootloader) */
#define BL_REGION_SIZE   0x000800u   /* reserved bootloader region (2 KB)         */

#define BL_LED_BIT       0u          /* RB0 (TODO: actual board LED pin)          */

#define BL_UART_FOSC     48000000u   /* system clock (HFINTOSC+PLL, from CONFIG)  */
#define BL_UART_BAUD     57600u

#endif /* BL_CONFIG_H */

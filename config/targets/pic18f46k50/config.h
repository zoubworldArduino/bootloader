/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file config.h \brief PIC18F46K50 (Microchip 8-bit, EUSART). UNVERIFIED — see src/pic18/README. */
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

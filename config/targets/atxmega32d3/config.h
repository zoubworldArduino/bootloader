/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file config.h
 * \brief Per-target configuration — ATxmega32D3. 8-bit AVR XMEGA, 32 KB app flash,
 *        4 KB BOOT section at 0x8000, flash page = 256 B (no FAR — app region fits
 *        in the 16-bit near window). TQFP/QFN-64-1 pin group.
 */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H

/* App region = everything below the BOOT section (BOOT starts at 0x8000). */
#define BL_APP_REGION    0x8000u

#define BL_LED_PORT      PORTR       /* PR0 = LED bank on XMEGA-A3 Xplained */
#define BL_LED_BIT       0u
#define BL_UART_BAUD     9600u       /* USARTC0; F_CPU = 2 MHz int. RC from the build */

#endif /* BL_CONFIG_H */

/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file config.h
 * \brief Per-target configuration — ATxmega128A3U. 8-bit AVR XMEGA, 128 KB app
 *        flash, 8 KB BOOT section at 0x20000, flash page = 512 B. Flash > 64 KB →
 *        FAR addressing (NVM_ADDR2 / RAMPZ). USB part. TQFP/QFN-64-1 pin group.
 */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H

/* App region = everything below the BOOT section (BOOT starts at 0x20000). */
#define BL_APP_REGION    0x20000u

#define BL_LED_PORT      PORTR       /* PR0 = LED bank on XMEGA-A3U Xplained */
#define BL_LED_BIT       0u
#define BL_UART_BAUD     9600u       /* USARTC0; F_CPU = 2 MHz int. RC from the build */

#endif /* BL_CONFIG_H */

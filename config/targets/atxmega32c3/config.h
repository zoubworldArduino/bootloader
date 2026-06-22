/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file config.h
 * \brief Per-target configuration — ATxmega32C3. 32 KB app flash, 4 KB BOOT @
 *        0x8000, flash page 256 B, no FAR. USB part. TQFP/QFN-64-1 pin group.
 */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H

#define BL_APP_REGION    0x8000u     /* app region = below BOOT (starts at 0x8000) */
#define BL_LED_PORT      PORTR
#define BL_LED_BIT       0u
#define BL_UART_BAUD     9600u       /* USARTC0; F_CPU = 2 MHz int. RC from the build */

#endif /* BL_CONFIG_H */

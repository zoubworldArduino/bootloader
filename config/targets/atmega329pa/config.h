/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/** \file config.h \brief atmega329pa (classic AVR LCD, TQFP/QFN-64-2 group). App region =
 *  below the BOOT section (0x7000). LED on PB0 (board-dependent). 8 MHz int RC. */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H
#define BL_APP_REGION    0x7000u
#define BL_LED_BIT       0u          /* PB0 (board-dependent) */
#define BL_UART_BAUD     38400u      /* USART0; F_CPU 8 MHz int RC */
#endif

/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/** \file config.h \brief atmega1281 (classic AVR, TQFP/QFN-64-3 group). App region =
 *  everything below the BOOT section (0x1E000). LED on PB0 (board-dependent). */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H
#define BL_APP_REGION    0x1E000u
#define BL_LED_BIT       0u          /* PB0 (board-dependent) */
#define BL_UART_BAUD     115200u     /* USART0; F_CPU from the build (-DF_CPU) */
#endif

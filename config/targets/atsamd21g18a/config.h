/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file config.h
 * \brief Per-target configuration — ATSAMD21G18A (Arduino Zero class).
 * Reuses the shared SAMD2x drivers; only the SERCOM driver is SAMD21-specific.
 */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H

#define BL_APP_BASE      0x00002000u   /* app after 8 KB bootloader */
#define BL_REGION_SIZE   0x00002000u

#define BL_LED_PIN       17u           /* PA17 (Arduino Zero LED) */

#define BL_UART_SERCOM   3u            /* SERCOM3 */
#define BL_UART_BAUD     115200u
#define BL_UART_TX_PIN   22u           /* PA22 = SERCOM3/PAD0 (mux C) */
#define BL_UART_RX_PIN   23u           /* PA23 = SERCOM3/PAD1 (mux C) */
#define BL_UART_PINMUX   2u            /* peripheral function C */
#define BL_UART_RXPO     1u
#define BL_UART_TXPO     0u

#endif /* BL_CONFIG_H */

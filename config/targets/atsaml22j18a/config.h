/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/** \file config.h \brief ATSAML22J18A (Cortex-M0+ low-power, 256 KB flash, 32 KB RAM).
 *  Reuses the SAMD NVMCTRL (U2207, 256 B row / 64 B page) + PORT (U2210) drivers;
 *  SERCOM0..3 + OSC16M @ 16 MHz are SAML22-specific. UART pins mirror the
 *  SAMC21/SAML21 default (PA22/PA23 SERCOM3, mux C). */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H
#define BL_APP_BASE      0x00002000u
#define BL_REGION_SIZE   0x00002000u
#define BL_LED_PIN       15u           /* PA15 */
#define BL_UART_SERCOM   3u
#define BL_UART_BAUD     115200u
#define BL_UART_TX_PIN   22u           /* PA22 SERCOM3/PAD0 mux C */
#define BL_UART_RX_PIN   23u           /* PA23 SERCOM3/PAD1 mux C */
#define BL_UART_PINMUX   2u            /* peripheral function C */
#define BL_UART_RXPO     1u            /* RX on PAD1 */
#define BL_UART_TXPO     0u            /* TX on PAD0 */
#endif

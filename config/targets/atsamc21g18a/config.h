/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/** \file config.h \brief ATSAMC21G18A (Cortex-M0+, CAN, 5 V). Reuses SAMD NVMCTRL/PORT;
 *  SERCOM + clock are SAMC21-specific (OSC48M/MCLK/PCHCTRL). */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H
#define BL_APP_BASE      0x00002000u
#define BL_REGION_SIZE   0x00002000u
#define BL_LED_PIN       15u           /* PA15 */
#define BL_UART_SERCOM   3u
#define BL_UART_BAUD     115200u
#define BL_UART_TX_PIN   22u           /* PA22 SERCOM3/PAD0 mux C */
#define BL_UART_RX_PIN   23u           /* PA23 SERCOM3/PAD1 mux C */
#define BL_UART_PINMUX   2u
#define BL_UART_RXPO     1u
#define BL_UART_TXPO     0u
#endif

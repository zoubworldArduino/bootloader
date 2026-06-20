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

/* CAN transport (M_CAN, TRANSPORT=can). CAN0 on PA24/PA25 (TX/RX, mux I=8).
 * Byte<->frame convention in src/samc21/driver/can/driver_mcan_samc21.h. */
#define BL_CAN_INSTANCE  0u            /* CAN0 */
#define BL_CAN_BITRATE   500000u       /* nominal 500 kbit/s (timing in driver) */
#define BL_CAN_TX_ID     0x7AAu        /* device->host frame id (cfg->address)  */
#define BL_CAN_RX_ID     0x7BBu        /* host->device id (accept-all in build) */
#define BL_CAN_TX_PIN    24u           /* PA24 CAN0/TX  mux I */
#define BL_CAN_RX_PIN    25u           /* PA25 CAN0/RX  mux I */
#define BL_CAN_PINMUX    8u            /* peripheral function I (CAN)           */

/* LIN transport (SERCOM USART LIN-master, TRANSPORT=lin). Reuses the USART pins
 * (PA22/PA23 SERCOM3) and bit-rate range. Convention in driver_lin_samc21.h. */
#define BL_LIN_SERCOM    3u            /* SERCOM3 (shared with USART pins)      */
#define BL_LIN_BAUD      19200u        /* typical LIN bit rate                  */
#define BL_LIN_PID       0x3Cu         /* master request frame PID              */
#define BL_LIN_TX_PIN    22u           /* PA22 SERCOM3/PAD0 mux C               */
#define BL_LIN_RX_PIN    23u           /* PA23 SERCOM3/PAD1 mux C               */
#define BL_LIN_PINMUX    2u
#define BL_LIN_RXPO      1u
#define BL_LIN_TXPO      0u
#endif

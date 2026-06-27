/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/** \file config.h \brief at90can128 (classic AVR, TQFP/QFN-64-3 group). App region =
 *  everything below the BOOT section (0x1E000). LED on PB0 (board-dependent). */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H
#define BL_APP_REGION    0x1E000u
#define BL_LED_BIT       0u          /* PB0 (board-dependent) */
#define BL_UART_BAUD     115200u     /* USART0; F_CPU from the build (-DF_CPU) */

/* Native Atmel CAN module (TRANSPORT=can). Classic CAN 2.0, 11-bit ids, polled;
 * timing constants (CANBT1..3) live in driver_can_at90can.c (500 kbit/s @ 16 MHz). */
#define BL_CAN_INSTANCE  0u           /* single on-chip CAN controller          */
#define BL_CAN_BITRATE   500000u      /* nominal 500 kbit/s (timing in driver)  */
#define BL_CAN_TX_ID     0x7AAu       /* device->host frame id (cfg->address)   */
#define BL_CAN_RX_ID     0x7BBu       /* host->device id (accept-all in build)  */
#endif

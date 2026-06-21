/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file config.h \brief CH32V307 (WCH, RISC-V RV32IMAFC). Flash 256KB @0x08000000. */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H
#define BL_APP_BASE      0x08002000u   /* app after 8 KB bootloader */
#define BL_REGION_SIZE   0x00002000u
#define BL_UART_PCLK     8000000u      /* PB2/APB2 (IRC8M / HSI reset clock) */
#define BL_UART_BAUD     115200u
#define BL_LED_PIN       1u            /* PA1 (board-dependent) */
#endif

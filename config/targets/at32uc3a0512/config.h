/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file config.h \brief AT32UC3A0512 (AVR32 UC3A). UNVERIFIED — see src/at32uc3/README. */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H
#define BL_APP_BASE      0x80002000u   /* flash 0x80000000 + 8 KB bootloader */
#define BL_REGION_SIZE   0x00002000u   /* 8 KB boot region (blhex image ~6.5 KB at -Os, gc-sections) */
#define BL_LED_PORT      1u            /* GPIO port (TODO: board LED port) */
#define BL_LED_BIT       27u           /* TODO: board LED pin */
#define BL_UART_MCK      12000000u     /* TODO: actual PM/PBA clock */
#define BL_UART_BAUD     57600u
#endif

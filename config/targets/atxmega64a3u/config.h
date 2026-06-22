/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file config.h
 * \brief Per-target configuration — ATxmega64A3U. 64 KB app flash, 4 KB BOOT @
 *        0x10000, flash page 256 B, FAR. USB part. TQFP/QFN-64-1 pin group.
 */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H

#define BL_APP_REGION    0x10000u
#define BL_LED_PORT      PORTR
#define BL_LED_BIT       0u
#define BL_UART_BAUD     9600u

#endif /* BL_CONFIG_H */

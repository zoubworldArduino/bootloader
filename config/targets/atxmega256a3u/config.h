/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file config.h
 * \brief Per-target configuration — ATxmega256A3U. 256 KB app flash, 8 KB BOOT @
 *        0x40000, flash page 512 B, FAR. USB part. TQFP/QFN-64-1 pin group.
 */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H

#define BL_APP_REGION    0x40000u
#define BL_LED_PORT      PORTR
#define BL_LED_BIT       0u
#define BL_UART_BAUD     9600u

#endif /* BL_CONFIG_H */

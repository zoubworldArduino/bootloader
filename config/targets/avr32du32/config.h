/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/** \file config.h \brief AVR32DU32 (modern AVR Dx, USB-capable, 32 KB flash / 4 KB RAM).
 *  Boot region at the BOTTOM of flash; application above it at BL_APP_BASE. USART0 on
 *  PA0/PA1. LED on PA7. F_CPU comes from the build (-DF_CPU). */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H

#define BL_APP_BASE      0x1000u     /* 4 KB boot region (BOOTSIZE fuse) */
#define BL_LED_BIT       7u          /* PA7 */
#define BL_UART_BAUD     115200u

#endif /* BL_CONFIG_H */

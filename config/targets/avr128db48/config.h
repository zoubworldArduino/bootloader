/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/** \file config.h \brief AVR128DB48 — AVR Dx, 128 KB flash, flash page 512 B.
 *  NVMCTRL FLPER/FLWR; flash > 64 KB so only a 32 KB window is mapped — driver pins
 *  FLMAP=SECTION0 (low 32 KB) for boot+app. USART0 on PA0/PA1, LED on PA7. 48p-1. */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H

#define BL_FLASH_SIZE    (128u * 1024u)
#define BL_APP_BASE      0x1000u     /* 4 KB boot region */
#define BL_LED_BIT       7u          /* PA7 */
#define BL_UART_BAUD     115200u

#endif /* BL_CONFIG_H */

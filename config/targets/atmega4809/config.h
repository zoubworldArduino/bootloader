/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/** \file config.h \brief ATmega4809 — megaAVR-0, 48 KB flash, flash page 128 B.
 *  avrxmega3 core; NVMCTRL PAGEERASE/PAGEWRITE. Boot region at the bottom of flash,
 *  application above it at BL_APP_BASE. USART0 on PA0/PA1, LED on PA7. 48p-1 group. */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H

#define BL_FLASH_SIZE    (48u * 1024u)
#define BL_APP_BASE      0x0800u     /* 2 KB boot region */
#define BL_LED_BIT       7u          /* PA7 */
#define BL_UART_BAUD     115200u

#endif /* BL_CONFIG_H */

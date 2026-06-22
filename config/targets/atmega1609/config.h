/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/** \file config.h \brief ATmega1609 — megaAVR-0, 16 KB flash, flash page 128 B.
 *  avrxmega3 core; NVMCTRL PAGEERASE/PAGEWRITE. USART0 on PA0/PA1, LED on PA7. 48p-1. */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H

#define BL_FLASH_SIZE    (16u * 1024u)
#define BL_APP_BASE      0x0800u     /* 2 KB boot region */
#define BL_LED_BIT       7u          /* PA7 */
#define BL_UART_BAUD     115200u

#endif /* BL_CONFIG_H */

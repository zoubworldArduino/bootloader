/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/** \file config.h \brief AVR32DA48S — AVR Dx (secure variant of AVR32DA48), 32 KB
 *  flash, flash page 512 B. Identical NVMCTRL/USART/PORT IP as AVR32DA48; built with
 *  -mmcu=avr32da48 (no separate secure device specs). 48p-1 group. */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H

#define BL_FLASH_SIZE    (32u * 1024u)
#define BL_APP_BASE      0x1000u     /* 4 KB boot region */
#define BL_LED_BIT       7u          /* PA7 */
#define BL_UART_BAUD     115200u

#endif /* BL_CONFIG_H */

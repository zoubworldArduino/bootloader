/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/** \file config.h \brief AVR128DA48S — AVR Dx (secure variant of AVR128DA48), 128 KB
 *  flash, flash page 512 B. Identical IP as AVR128DA48; built with -mmcu=avr128da48
 *  (no separate secure device specs). FLMAP=SECTION0 window. 48p-1 group. */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H

#define BL_FLASH_SIZE    (128u * 1024u)
#define BL_APP_BASE      0x1000u     /* 4 KB boot region */
#define BL_LED_BIT       7u          /* PA7 */
#define BL_UART_BAUD     115200u

#endif /* BL_CONFIG_H */

/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file config.h
 * \brief Per-target configuration — ATmega328P (Arduino Uno). 8-bit AVR.
 */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H

/* Application region: everything below the boot section. With a 4 KB boot
 * section (BOOTSZ), the bootloader starts at 0x7000 → app region = [0, 0x7000). */
#define BL_APP_REGION    0x7000u

#define BL_LED_BIT       5u          /* PB5 = Arduino Uno D13 */
#define BL_UART_BAUD     115200u     /* USART0; F_CPU comes from the build (-DF_CPU) */

#endif /* BL_CONFIG_H */

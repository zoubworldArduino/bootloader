/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file config.h
 * \brief Per-target configuration — ATmega2560 (Arduino Mega). 8-bit AVR, 256 KB
 *        flash (far addressing). Reuses the ATmega328P USART/GPIO/HAL port.
 */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H

/* App region = everything below the boot section. 8 KB boot → starts at 0x3E000. */
#define BL_APP_REGION    0x3E000u

#define BL_LED_BIT       7u          /* PB7 = Arduino Mega D13 */
#define BL_UART_BAUD     115200u     /* USART0; F_CPU from the build (-DF_CPU) */

#endif /* BL_CONFIG_H */

/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file config.h
 * \brief Per-target configuration — AT90USB1287 (Microchip/Atmel AVR 8-bit, USB
 *        device). 128 KB flash (far addressing, like the ATmega2560). Reuses the
 *        ATmega328P startup/hal/transport-binding port; USART1 + PORTD LED are
 *        chip-specific (this MCU has no USART0).
 */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H

/* App region = everything below the boot section. Largest boot section is 8 KB
 * (BOOTSZ=00, 4096 words) on 128 KB flash → bootloader starts at 0x1E000. */
#define BL_APP_REGION    0x1E000u

#define BL_LED_BIT       7u          /* PD7 (AT90USBKEY/Teensy++ LED on PORTD) */
#define BL_UART_BAUD     115200u     /* USART1; F_CPU from the build (-DF_CPU) */

#endif /* BL_CONFIG_H */

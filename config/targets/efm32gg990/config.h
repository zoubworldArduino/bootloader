/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file config.h
 *  \brief EFM32GG990F1024 (Silicon Labs "Giant Gecko", Cortex-M3). Flash 1 MB
 *         @0x00000000, RAM 128 KB @0x20000000. Reset clock = HFRCO 14 MHz. */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H
#include "mcu.h"

#define BL_APP_BASE      0x00004000u   /* app after the 16 KB bootloader region   */
#define BL_REGION_SIZE   0x00004000u   /* 16 KB bootloader (4 x 4 KB pages)        */

/* UART0: peripheral clock = HFPERCLK = HFRCO 14 MHz at reset. */
#define BL_UART_PCLK     14000000u
#define BL_UART_BAUD     115200u
/* UART0 LOCATION 1 maps TX=PE0, RX=PE1 on the STK3700 expansion header. */
#define BL_UART_LOC      1u

/* STK3700 user LEDs are PE2 / PE3. We use PE2. */
#define BL_LED_PORT      GPIO_PORTE
#define BL_LED_PIN       2u

#endif

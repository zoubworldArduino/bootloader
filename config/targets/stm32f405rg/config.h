/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file config.h \brief STM32F405RG (Cortex-M4, ST). Flash 1MB @0x08000000. */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H
#include "mcu.h"
#define BL_APP_BASE      0x08004000u   /* app after sector 0 (16 KB bootloader) */
#define BL_REGION_SIZE   0x00004000u
#define BL_UART_PCLK     16000000u     /* APB1 = HSI 16 MHz (reset) */
#define BL_UART_BAUD     115200u
#define BL_LED_GPIO      GPIOD         /* STM32F4-Discovery green LED PD12 */
#define BL_LED_PIN       12u
#define BL_LED_RCC_EN    RCC_AHB1ENR_GPIODEN
#endif

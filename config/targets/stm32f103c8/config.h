/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file config.h \brief STM32F103C8 (Cortex-M3, ST). Flash 64KB @0x08000000, RAM 20KB. */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H
#include "mcu.h"
#define BL_APP_BASE      0x08002000u   /* app after 8 KB bootloader region */
#define BL_REGION_SIZE   0x00002000u
#define BL_UART_PCLK     8000000u       /* PCLK2 = HSI 8 MHz (reset clock) */
#define BL_UART_BAUD     115200u
#define BL_LED_PIN       1u             /* status LED on PA1 (board config) */
#endif

/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file config.h \brief STM32G431 (Cortex-M4F, ST). Flash 128KB @0x08000000, RAM 32KB. */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H
#include "mcu.h"
#define BL_APP_BASE      0x08002000u   /* app after 8 KB bootloader region (4 x 2 KB pages) */
#define BL_REGION_SIZE   0x00002000u
#define BL_UART_PCLK     16000000u      /* PCLK1 = HSI16 16 MHz (reset clock) */
#define BL_UART_BAUD     115200u
#define BL_LED_PIN       5u             /* Nucleo-G431 user LED LD2 on PA5 */
#endif

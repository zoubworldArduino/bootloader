/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file config.h \brief TM4C123GH6PM (Cortex-M4F, Texas Instruments Tiva C). Flash 256 KB @0x00000000. */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H
#include "mcu.h"
#define BL_APP_BASE      0x00008000u   /* app after the 32 KB bootloader region */
#define BL_REGION_SIZE   0x00008000u
#define BL_UART_BAUD     115200u
/* TM4C123 Launchpad: UART0 on PA0(RX)/PA1(TX); RGB LED on PORTF PF1 (red). */
#define BL_LED_PIN       1u            /* PF1 = Launchpad red LED (active-high)  */
#endif

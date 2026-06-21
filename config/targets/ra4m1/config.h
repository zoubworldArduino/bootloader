/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file config.h \brief Renesas RA4M1 (R7FA4M1AB, Cortex-M4F). Arduino UNO R4 MCU. Flash 256 KB @0x00000000. */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H
#include "mcu.h"
#define BL_APP_BASE      0x00008000u   /* app after the 32 KB bootloader region */
#define BL_REGION_SIZE   0x00008000u
#define BL_UART_BAUD     115200u
/* RA4M1 / Arduino UNO R4: SCI2 UART on P301(RXD)/P302(TXD); on-board LED on P102. */
#define BL_LED_PIN       2u            /* P102 = Arduino UNO R4 D13 LED           */
#endif

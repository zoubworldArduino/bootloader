/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file config.h \brief nRF52840 (Cortex-M4F, Nordic). Flash 1MB @0x00000000. */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H
#include "mcu.h"
#define BL_APP_BASE      0x00008000u   /* app after the 32 KB bootloader region */
#define BL_REGION_SIZE   0x00008000u
#define BL_UART_BAUD     115200u
/* nRF52840 DK pin map (P0.xx). The legacy UART pin mux is fully flexible. */
#define BL_UART_TXD_PIN  6u            /* P0.06 = DK virtual COM TXD            */
#define BL_UART_RXD_PIN  8u            /* P0.08 = DK virtual COM RXD            */
#define BL_LED_PIN       13u           /* P0.13 = DK LED1 (active-low)          */
#endif

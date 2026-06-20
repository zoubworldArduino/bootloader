/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/** \file config.h \brief NXP/Freescale Kinetis MK64FN1M0VLL12 (Cortex-M4F, 1 MB flash,
 *  256 KB RAM). FTFE program-flash (4 KB sector erase / 8 B phrase program). UART0 on
 *  PTB16/PTB17 (FRDM-K64F). Status LED on PTB22 (red, active-low). */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H
#define BL_APP_BASE      0x00002000u    /* 8 KB boot region (2 FTFE sectors) */
#define BL_REGION_SIZE   0x00002000u
#define BL_LED_PIN       22u            /* PTB22 */
#define BL_UART_BAUD     115200u
#endif

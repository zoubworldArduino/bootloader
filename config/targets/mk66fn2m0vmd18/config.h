/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/** \file config.h \brief NXP/Freescale Kinetis MK66FN2M0VMD18 (Cortex-M4F, 2 MB flash,
 *  256 KB RAM). SAME FTFE program-flash IP as the MK64FN1M0 (4 KB sector erase / 8 B
 *  phrase program, FCCOB command interface) — so the MK64 FTFE/UART/startup/HAL are all
 *  reused verbatim; only the flash size differs (2 MB vs 1 MB). UART0 on PTB16/PTB17
 *  (same as the MK64 default). Status LED on the shared PORTB/GPIOB block (PTB22). */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H
#define BL_APP_BASE      0x00002000u    /* 8 KB boot region (2 FTFE sectors) */
#define BL_REGION_SIZE   0x00002000u
#define BL_FLASH_SIZE    (2u * 1024u * 1024u)  /* MK66FN2M0: 2 MB program flash */
#define BL_LED_PIN       22u            /* PTB22 (shared Kinetis GPIO block) */
#define BL_UART_BAUD     115200u
#endif

/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file config.h \brief RP2040 (Raspberry Pi Pico, Cortex-M0+). External QSPI
 *  flash 2 MB at XIP 0x10000000; boot2 (256 B) + 32 KB bootloader region. */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H
#include "mcu.h"

/* Flash geometry (external QSPI, Pico default W25Q16 = 2 MB). */
#define BL_FLASH_SIZE    (2u * 1024u * 1024u)
#define BL_FLASH_SECTOR  0x1000u        /* 4 KB erase sector  */
#define BL_FLASH_PAGE    0x100u         /* 256-byte program page */

/* Layout: 0x10000000 boot2(256B) | bootloader 32KB | app. */
#define BL_REGION_SIZE   0x00008000u    /* 32 KB bootloader region (incl. boot2) */
#define BL_APP_BASE      (RP2040_XIP_BASE + BL_REGION_SIZE)  /* 0x10008000 */

/* UART0 (PL011): GPIO0 TX / GPIO1 RX. clk_peri assumed = BL_UART_PCLK (see
 * driver_uart_pl011.c note; real clk_peri after PLL setup is a HW TODO). */
#define BL_UART_TX_PIN   0u
#define BL_UART_RX_PIN   1u
#define BL_UART_PCLK     48000000u      /* assumed clk_peri (Hz) */
#define BL_UART_BAUD     115200u

/* On-board Pico LED on GPIO25 (SIO). */
#define BL_LED_PIN       25u

#endif

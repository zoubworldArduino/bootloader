/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file config.h \brief ESP32 (original, Espressif Xtensa LX6, dual-core). EXTERNAL
 *  XIP SPI flash; instruction-bus (IROM) window @0x400D0000. App image lives in
 *  flash; the bootloader runs from internal SRAM (loaded by the ROM bootloader). */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H

/* Application start in the IROM (instruction-bus) flash window. The 0x10000 offset
 * mirrors the conventional esp-idf "factory" app offset (after 2nd-stage +
 * partitions). IROM window base on the original ESP32 is 0x400D0000. */
#define BL_APP_BASE      0x400E0000u
#define BL_REGION_SIZE   0x00004000u   /* 16 KB reserved SRAM image budget         */

/* UART0 source clock after ROM bring-up: APB @ 80 MHz on the original ESP32. */
#define BL_UART_PCLK     80000000u
#define BL_UART_BAUD     115200u

/* LED: GPIO2 is the on-board status LED on most ESP32 DevKits and lives in the
 * first GPIO word (GPIO0..31), so hal_led()'s single-word write covers it. */
#define BL_LED_PIN       2u

#endif

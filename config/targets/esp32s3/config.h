/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file config.h \brief ESP32-S3 (Espressif Xtensa LX7, dual-core, USB). EXTERNAL
 *  XIP SPI flash; instruction-bus window @0x42000000. App image lives in flash;
 *  the bootloader runs from internal SRAM (loaded by the ROM bootloader). */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H

/* Application start in the IROM (instruction-bus) flash window. 0x10000 mirrors
 * the conventional esp-idf "factory" app offset (after 2nd-stage + partitions). */
#define BL_APP_BASE      0x42010000u
#define BL_REGION_SIZE   0x00004000u   /* 16 KB reserved SRAM image budget        */

/* UART0 source clock after ROM bring-up: APB @ 80 MHz on ESP32-S3. */
#define BL_UART_PCLK     80000000u
#define BL_UART_BAUD     115200u

/* LED: GPIO48 is the on-board RGB/status LED on many ESP32-S3 DevKits; it lives
 * in the second GPIO word, so hal_led()'s single-word write only covers GPIO0..31.
 * Use a first-word pin (e.g. GPIO2) for a plain status LED on custom boards. */
#define BL_LED_PIN       2u

#endif

/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/** \file config.h \brief PIC32CM6408PL10032 (Microchip, Cortex-M0+ / ARMv6-M,
 *  PL10 family, 32-pin). 64 KB flash @ 0x0, 8 KB SRAM. FLAT PIC32CM NVMCTRL
 *  (U2207-style 256 B row erase) / PORT / SERCOM drivers + internal reset
 *  oscillator (4 MHz on GCLK0). */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H

/* Flash split: 8 KB boot region (32x 256 B erase rows) at flash start, app after. */
#define BL_APP_BASE      0x00002000u
#define BL_REGION_SIZE   0x00002000u

/* Status LED: PA11 (group 0, pin 11 → packed pin id 11). */
#define BL_LED_PIN       11u

/* USART transport: SERCOM0 on PA04 (PAD0/TX) and PA05 (PAD1/RX), peripheral mux C. */
#define BL_UART_SERCOM   0u
#define BL_UART_BAUD     115200u
#define BL_UART_TX_PIN   4u            /* PA04 SERCOM0/PAD0 mux C */
#define BL_UART_RX_PIN   5u            /* PA05 SERCOM0/PAD1 mux C */
#define BL_UART_PINMUX   2u            /* peripheral function C (SERCOM0) */
#define BL_UART_RXPO     1u            /* RX on PAD1 */
#define BL_UART_TXPO     0u            /* TX on PAD0 */

#endif /* BL_CONFIG_H */

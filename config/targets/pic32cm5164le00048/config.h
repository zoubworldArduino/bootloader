/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/** \file config.h \brief PIC32CM5164LE00048 (Microchip, Cortex-M23 / ARMv8-M baseline, TrustZone LE). 512 KB flash @
 *  0x0, 64 KB SRAM. SAML-gen SERCOM + U2802-style 256 B row-erase NVMCTRL (same M23 IP as the 1216LE/5164LS siblings; reuses pic32cm_ls_regs.h). Boots Secure; TrustZone unused. Shared FLAT PIC32CM NVMCTRL / PORT / SERCOM
 *  drivers + internal reset oscillator on GCLK0. */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H

/* Flash split: boot region at flash start, app after (build app at APP_ORIGIN). */
#define BL_APP_BASE      0x00004000u
#define BL_REGION_SIZE   0x00004000u

/* Status LED: PA15 (group 0, pin 15 -> packed pin id 15). */
#define BL_LED_PIN       15u

/* USART transport: SERCOM0 on PA04 (PAD0/TX) and PA05 (PAD1/RX), peripheral mux D. */
#define BL_UART_SERCOM   0u
#define BL_UART_BAUD     115200u
#define BL_UART_TX_PIN   4u            /* PA04 SERCOM0/PAD0 mux D */
#define BL_UART_RX_PIN   5u            /* PA05 SERCOM0/PAD1 mux D */
#define BL_UART_PINMUX   3u            /* peripheral function D (SERCOM0) */
#define BL_UART_RXPO     1u            /* RX on PAD1 */
#define BL_UART_TXPO     0u            /* TX on PAD0 */

#endif /* BL_CONFIG_H */

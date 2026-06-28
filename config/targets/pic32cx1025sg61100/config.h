/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/** \file config.h \brief PIC32CX1025SG61100 (Microchip, Cortex-M4F / ARMv7E-M,
 *  100-pin TQFP/TFBGA). 1 MB flash @ 0x0, 256 KB SRAM @ 0x20000000 (REAL, from the
 *  PIC32CX-SG61_DFP). FLAT PIC32CX NVMCTRL (U2409-style block erase) / PORT / SERCOM
 *  drivers + DFLL48M reset clock (48 MHz). The 100- and 128-pin SG61 parts share
 *  the same die ("1025"), IP and this configuration. */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H

/* Flash split: 16 KB boot region (2x 8 KB erase blocks) at flash start, app after. */
#define BL_APP_BASE      0x00004000u
#define BL_REGION_SIZE   0x00004000u

/* Status LED: PA15 (group 0, pin 15 → packed pin id 15). */
#define BL_LED_PIN       15u

/* USART transport: SERCOM0 on PA04 (PAD0/TX) and PA05 (PAD1/RX), peripheral mux D.
 * Pins/pads/mux are REAL, from the PIC32CX-SG61 DFP (atdf): PA04 PAD0 func D ioset3,
 * PA05 PAD1 func D ioset3. */
#define BL_UART_SERCOM   0u
#define BL_UART_BAUD     115200u
#define BL_UART_TX_PIN   4u            /* PA04 SERCOM0/PAD0 mux D */
#define BL_UART_RX_PIN   5u            /* PA05 SERCOM0/PAD1 mux D */
#define BL_UART_PINMUX   3u            /* peripheral function D (SERCOM0) */
#define BL_UART_RXPO     1u            /* RX on PAD1 */
#define BL_UART_TXPO     0u            /* TX on PAD0 */

#endif /* BL_CONFIG_H */

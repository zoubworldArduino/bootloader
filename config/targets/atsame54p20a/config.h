/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/** \file config.h \brief ATSAME54P20A (Cortex-M4F, 1 MB flash, 256 KB RAM). Near-clone
 *  of the SAME51J20A: reuses the SAMD PORT driver + shared SERCOM transport; clock keeps
 *  the 48 MHz DFLL reset clock; flash is the U2409 NVMCTRL (8 KB block erase, 512 B page
 *  write). The SAME54 adds SERCOM6/7. UART default mirrors the SAME51 (PA22/PA23 SERCOM3,
 *  mux C) which is also the SAM E54 Xplained Pro EDBG virtual COM mapping. */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H
#define BL_APP_BASE      0x00002000u
#define BL_REGION_SIZE   0x00002000u
#define BL_LED_PIN       15u           /* PA15 */
#define BL_UART_SERCOM   3u
#define BL_UART_BAUD     115200u
#define BL_UART_TX_PIN   22u           /* PA22 SERCOM3/PAD0 mux C */
#define BL_UART_RX_PIN   23u           /* PA23 SERCOM3/PAD1 mux C */
#define BL_UART_PINMUX   2u            /* peripheral function C */
#define BL_UART_RXPO     1u            /* RX on PAD1 */
#define BL_UART_TXPO     0u            /* TX on PAD0 */
#endif

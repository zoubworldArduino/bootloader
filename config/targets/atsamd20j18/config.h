/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file config.h
 * \brief Per-target configuration — ATSAMD20J18 (directive #8/Q8).
 *
 * One CPU per binary; lists the enabled protocol(s) and, per protocol, the
 * pin/IO-set. Pin ids are PORT group-A pin numbers (PAxx) unless noted.
 */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H

/* --- Memory placement (matches linker/samd20j18_bootzone.ld) --------------- */
#define BL_APP_BASE      0x00002000u   /* application starts after 8 KB BL */
#define BL_REGION_SIZE   0x00002000u   /* reserved bootloader region (8 KB) */

/* --- Status LED ----------------------------------------------------------- */
#define BL_LED_PIN       14u           /* PA14 (SAMD20 Xplained Pro LED0) */

/* --- Enabled protocol: USART (SAM-BA / arduino-like) ---------------------- */
#define BL_UART_SERCOM   3u            /* SERCOM3 */
#define BL_UART_BAUD     115200u
#define BL_UART_TX_PIN   22u           /* PA22 = SERCOM3/PAD0 (mux C) */
#define BL_UART_RX_PIN   23u           /* PA23 = SERCOM3/PAD1 (mux C) */
#define BL_UART_PINMUX   2u            /* peripheral function C */
#define BL_UART_RXPO     1u            /* RX on PAD1 */
#define BL_UART_TXPO     0u            /* TX on PAD0 */

/* --- Alternate transport: I2C target (build with TRANSPORT=i2c) ------------ */
#define BL_I2C_SERCOM    3u            /* SERCOM3 as I2C target */
#define BL_I2C_ADDR      0x42u         /* 7-bit target address */
#define BL_I2C_SDA_PIN   22u           /* PA22 = SERCOM3/PAD0 (mux C) */
#define BL_I2C_SCL_PIN   23u           /* PA23 = SERCOM3/PAD1 (mux C) */
#define BL_I2C_PINMUX    2u            /* peripheral function C */

/* --- Alternate transport: SPI target (build with TRANSPORT=spi) ------------ */
#define BL_SPI_SERCOM    1u            /* SERCOM1 as SPI target */
#define BL_SPI_MOSI_PIN  16u           /* PA16 = SERCOM1/PAD0 (mux C) */
#define BL_SPI_SCK_PIN   17u           /* PA17 = SERCOM1/PAD1 (mux C) */
#define BL_SPI_MISO_PIN  18u           /* PA18 = SERCOM1/PAD2 (mux C) */
#define BL_SPI_PINMUX    2u            /* peripheral function C */

/* --- Gateway downstream link (APP=gateway): I2C on a 2nd SERCOM ------------ */
/* Host side = USART (BL_UART_* on SERCOM3); downstream = I2C on SERCOM0. */
#define GW_DN_I2C_SERCOM 0u
#define GW_DN_I2C_ADDR   0x42u
#define GW_DN_SDA_PIN    8u            /* PA08 = SERCOM0/PAD0 (mux C) */
#define GW_DN_SCL_PIN    9u            /* PA09 = SERCOM0/PAD1 (mux C) */
#define GW_DN_PINMUX     2u            /* peripheral function C */

#endif /* BL_CONFIG_H */

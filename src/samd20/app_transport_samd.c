/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file app_transport.c
 * \brief Config-driven transport binding. Selects USART (default) or I2C target
 *        from config macros, so personalities don't hardcode a transport.
 */
#include "app_transport.h"
#include "transport.h"
#include "config.h"
#include "driver_sercom_U2201.h"
#include "driver_port_U2210.h"
#if defined(BL_TRANSPORT_CAN) || defined(BL_TRANSPORT_CANFD)
#include "driver_mcan_samc21.h"   /* M_CAN transport, classic or FD (SAMC21-only) */
#endif
#if defined(BL_TRANSPORT_LIN)
#include "driver_lin_samc21.h"    /* LIN-master over SERCOM (SAMC21-only target) */
#endif

void bl_setup_transport(void)
{
#if defined(BL_TRANSPORT_CAN) || defined(BL_TRANSPORT_CANFD)
    /* Bosch M_CAN on the configured CAN0/CAN1 pins (classic or FD per build).
     * Bytes are framed into CAN frames per the convention in driver_mcan_samc21.h. */
    port_u2210_set_mux(BL_CAN_TX_PIN, BL_CAN_PINMUX);
    port_u2210_set_mux(BL_CAN_RX_PIN, BL_CAN_PINMUX);
    transport_cfg_t cfg = { 0 };
    cfg.instance = BL_CAN_INSTANCE;
    cfg.bitrate  = BL_CAN_BITRATE;
    cfg.address  = BL_CAN_TX_ID;
    transport_select(&mcan_samc21_can, &cfg);
#elif defined(BL_TRANSPORT_LIN)
    /* LIN-master over SERCOM USART. Bytes carried as LIN response stream per the
     * convention in driver_lin_samc21.h. */
    port_u2210_set_mux(BL_LIN_TX_PIN, BL_LIN_PINMUX);
    port_u2210_set_mux(BL_LIN_RX_PIN, BL_LIN_PINMUX);
    transport_cfg_t cfg = { 0 };
    cfg.instance  = BL_LIN_SERCOM;
    cfg.bitrate   = BL_LIN_BAUD;
    cfg.address   = BL_LIN_PID;
    cfg.pin_rx_tx = (uint16_t)((BL_LIN_RXPO & 0x3u) | ((BL_LIN_TXPO & 0x1u) << 4));
    transport_select(&lin_samc21_lin, &cfg);
#elif defined(BL_TRANSPORT_I2C)
    /* SERCOM I2C target on the configured pins. */
    port_u2210_set_mux(BL_I2C_SDA_PIN, BL_I2C_PINMUX);
    port_u2210_set_mux(BL_I2C_SCL_PIN, BL_I2C_PINMUX);
    transport_cfg_t cfg = { 0 };
    cfg.instance = BL_I2C_SERCOM;
    cfg.address  = BL_I2C_ADDR;
    transport_select(&sercom_u2201_i2c, &cfg);
#elif defined(BL_TRANSPORT_SPI)
    /* SERCOM SPI target on the configured pins. */
    port_u2210_set_mux(BL_SPI_MOSI_PIN, BL_SPI_PINMUX);
    port_u2210_set_mux(BL_SPI_SCK_PIN,  BL_SPI_PINMUX);
    port_u2210_set_mux(BL_SPI_MISO_PIN, BL_SPI_PINMUX);
    transport_cfg_t cfg = { 0 };
    cfg.instance = BL_SPI_SERCOM;
    transport_select(&sercom_u2201_spi, &cfg);
#else
    /* USART (default). */
    port_u2210_set_mux(BL_UART_TX_PIN, BL_UART_PINMUX);
    port_u2210_set_mux(BL_UART_RX_PIN, BL_UART_PINMUX);
    transport_cfg_t cfg = { 0 };
    cfg.instance  = BL_UART_SERCOM;
    cfg.bitrate   = BL_UART_BAUD;
    cfg.pin_rx_tx = (uint16_t)((BL_UART_RXPO & 0x3u) | ((BL_UART_TXPO & 0x1u) << 4));
    transport_select(&sercom_u2201_usart, &cfg);
#endif
}

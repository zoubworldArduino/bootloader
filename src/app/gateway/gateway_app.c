/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file gateway_app.c
 * \brief Gateway personality (directive #52): relay bytes between two transports
 *        running simultaneously — host on USART, downstream on I2C. Lets you reach
 *        a downstream MCU *through* this bootloader. Demonstrates multiple
 *        transports active at once on different pin/IO sets (Q6/Q8).
 *
 * Uses the transport drivers directly (two independent instances), not the single
 * active-transport binding, since a gateway needs both endpoints live.
 */
#include "bl_app.h"
#include "hal.h"
#include "transport.h"
#include "config.h"
#include "driver_sercom_U2201.h"      /* declares both usart + i2c drivers */
#include "driver_port_U2210.h"

static void gw_begin(void)
{
    /* Host side: USART on SERCOM3. */
    port_u2210_set_mux(BL_UART_TX_PIN, BL_UART_PINMUX);
    port_u2210_set_mux(BL_UART_RX_PIN, BL_UART_PINMUX);
    transport_cfg_t host = { 0 };
    host.instance  = BL_UART_SERCOM;
    host.bitrate   = BL_UART_BAUD;
    host.pin_rx_tx = (uint16_t)((BL_UART_RXPO & 0x3u) | ((BL_UART_TXPO & 0x1u) << 4));
    sercom_u2201_usart.init(&host);

    /* Downstream: I2C target on a different SERCOM. */
    port_u2210_set_mux(GW_DN_SDA_PIN, GW_DN_PINMUX);
    port_u2210_set_mux(GW_DN_SCL_PIN, GW_DN_PINMUX);
    transport_cfg_t down = { 0 };
    down.instance = GW_DN_I2C_SERCOM;
    down.address  = GW_DN_I2C_ADDR;
    sercom_u2201_i2c.init(&down);

    hal_led(true);
}

static void gw_run(void)
{
    /* Bidirectional byte relay. */
    for (;;) {
        int h = sercom_u2201_usart.getc();
        if (h >= 0) sercom_u2201_i2c.putc((uint8_t)h);     /* host -> downstream */
        int d = sercom_u2201_i2c.getc();
        if (d >= 0) sercom_u2201_usart.putc((uint8_t)d);   /* downstream -> host */
    }
}

static const bl_app_t k_app_gateway = {
    .name = "gateway", .begin = gw_begin, .run = gw_run,
};

const bl_app_t *bl_app_selected(void) { return &k_app_gateway; }

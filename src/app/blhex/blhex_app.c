/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file blhex_app.c
 * \brief blhex personality: our Intel-HEX+ext protocol over USART. Wires the
 *        SERCOM USART transport to the blhex engine. bl_main() (src/core) owns
 *        the trigger/jump flow and calls begin()/run().
 */
#include "bl_app.h"
#include "hal.h"
#include "transport.h"
#include "bl_protocol.h"
#include "config.h"
#include "blhex.h"
#include "driver_sercom_U2201.h"
#include "driver_port_U2210.h"

static uint8_t    s_page[64];
static bl_image_t s_img;
static blhex_t    s_eng;

static bl_status_t emit(uint8_t c) { return transport_putc(c); }

static void blhex_begin(void)
{
    port_u2210_set_mux(BL_UART_TX_PIN, BL_UART_PINMUX);
    port_u2210_set_mux(BL_UART_RX_PIN, BL_UART_PINMUX);

    transport_cfg_t cfg = { 0 };
    cfg.instance  = BL_UART_SERCOM;
    cfg.bitrate   = BL_UART_BAUD;
    cfg.pin_rx_tx = (uint16_t)((BL_UART_RXPO & 0x3u) | ((BL_UART_TXPO & 0x1u) << 4));
    transport_select(&sercom_u2201_usart, &cfg);

    bl_image_begin(&s_img, s_page);
    blhex_init(&s_eng, emit, &s_img);
    hal_led(true);
}

static void blhex_run(void)
{
    for (;;) {
        int c = transport_getc();
        if (c >= 0) blhex_feed(&s_eng, (uint8_t)c);
    }
}

static const bl_app_t k_app_blhex = {
    .name = "blhex", .begin = blhex_begin, .run = blhex_run,
};

const bl_app_t *bl_app_selected(void) { return &k_app_blhex; }

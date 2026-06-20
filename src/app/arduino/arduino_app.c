/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file arduino_app.c
 * \brief Arduino-like personality: SAM-BA monitor over USART (bossac-compatible
 *        family). Wires the SERCOM USART transport to the samba protocol and owns
 *        the top-level bl_main() flow.
 */
#include "bl_app.h"
#include "hal.h"
#include "transport.h"
#include "bl_protocol.h"
#include "config.h"
#include "samba.h"
#include "driver_sercom_U2201.h"
#include "driver_port_U2210.h"

static uint8_t    s_page[64];
static bl_image_t s_img;
static samba_t    s_mon;

static bl_status_t emit(uint8_t c) { return transport_putc(c); }

static void arduino_begin(void)
{
    /* Mux the configured USART pins, then bind the transport. */
    port_u2210_set_mux(BL_UART_TX_PIN, BL_UART_PINMUX);
    port_u2210_set_mux(BL_UART_RX_PIN, BL_UART_PINMUX);

    transport_cfg_t cfg = { 0 };
    cfg.instance  = BL_UART_SERCOM;
    cfg.bitrate   = BL_UART_BAUD;
    cfg.pin_rx_tx = (uint16_t)((BL_UART_RXPO & 0x3u) | ((BL_UART_TXPO & 0x1u) << 4));
    transport_select(&sercom_u2201_usart, &cfg);

    bl_image_begin(&s_img, s_page);
    samba_init(&s_mon, emit, &s_img);
    hal_led(true);
}

static void arduino_run(void)
{
    for (;;) {
        int c = transport_getc();
        if (c >= 0) samba_feed(&s_mon, (uint8_t)c);
    }
}

static const bl_app_t k_app_arduino = {
    .name = "arduino", .begin = arduino_begin, .run = arduino_run,
};

const bl_app_t *bl_app_selected(void) { return &k_app_arduino; }

void bl_main(void)
{
    hal_clock_init();
    if (!hal_entry_trigger())
        hal_jump_to_app(hal_memmap()->app_base);

    const bl_app_t *app = bl_app_selected();
    app->begin();
    app->run();
}

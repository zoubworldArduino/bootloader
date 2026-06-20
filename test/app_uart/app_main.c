/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file app_main.c
 * \brief Basic client/test application (directive #36): brought up by the
 *        bootloader, it links at the app base, sets VTOR, prints a banner over
 *        USART, echoes received bytes and blinks the LED.
 *
 * Proves the full chain: bootloader receive -> flash -> verify -> jump -> app runs.
 * Reuses the same SAMD20 drivers as the bootloader (shared driver layer).
 */
#include "hal.h"
#include "transport.h"
#include "config.h"
#include "driver_sercom_U2201.h"
#include "driver_port_U2210.h"

static void uart_setup(void)
{
    port_u2210_set_mux(BL_UART_TX_PIN, BL_UART_PINMUX);
    port_u2210_set_mux(BL_UART_RX_PIN, BL_UART_PINMUX);
    transport_cfg_t cfg = { 0 };
    cfg.instance  = BL_UART_SERCOM;
    cfg.bitrate   = BL_UART_BAUD;
    cfg.pin_rx_tx = (uint16_t)((BL_UART_RXPO & 0x3u) | ((BL_UART_TXPO & 0x1u) << 4));
    transport_select(&sercom_u2201_usart, &cfg);
}

static void uart_puts(const char *s) { while (*s) transport_putc((uint8_t)*s++); }

/* The shared startup calls bl_main(); this is the application's entry. */
void bl_main(void)
{
    hal_clock_init();           /* clock + LED dir */
    uart_setup();
    uart_puts("\r\nAPP UART OK (zoubata) - echo + blink @115200\r\n");

    bool led = false;
    uint32_t cnt = 0;
    for (;;) {
        int c = transport_getc();
        if (c >= 0) transport_putc((uint8_t)c);     /* echo */
        if (++cnt >= 200000u) { cnt = 0; led = !led; hal_led(led); }  /* heartbeat */
    }
}

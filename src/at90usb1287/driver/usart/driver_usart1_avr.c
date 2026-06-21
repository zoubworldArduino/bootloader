/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_usart1_avr.c
 * \brief AT90USB1287 USART1, polled. Baud from F_CPU (16x mode), 8N1.
 *
 * The AT90USB1287 has no USART0 — only USART1 (UDR1/UCSR1A/B/C/UBRR1). Same
 * transport_drv_t contract and `avr_usart` symbol as the ATmega USART0 driver,
 * so app_transport_avr.c and the shared personalities/protocol run unchanged.
 */
#include "mcu.h"          /* <avr/io.h> */
#include "driver_usart_avr.h"

static bl_status_t u_init(const transport_cfg_t *cfg)
{
    uint32_t baud = cfg->bitrate ? cfg->bitrate : 115200u;
    uint16_t ubrr = (uint16_t)((F_CPU / (16UL * baud)) - 1UL);
    UBRR1H = (uint8_t)(ubrr >> 8);
    UBRR1L = (uint8_t)ubrr;
    UCSR1B = (1 << RXEN1) | (1 << TXEN1);
    UCSR1C = (1 << UCSZ11) | (1 << UCSZ10);     /* 8N1 */
    return BL_OK;
}

static bool u_data_ready(void) { return (UCSR1A & (1 << RXC1)) != 0; }

static int u_getc(void)
{
    if (!(UCSR1A & (1 << RXC1))) return -1;
    return (int)UDR1;
}

static bl_status_t u_putc(uint8_t c)
{
    while (!(UCSR1A & (1 << UDRE1))) { }
    UDR1 = c;
    return BL_OK;
}

static void u_flush(void) { while (!(UCSR1A & (1 << TXC1))) { } }

const transport_drv_t avr_usart = {
    .name = "usart", .init = u_init, .getc = u_getc, .putc = u_putc,
    .data_ready = u_data_ready, .flush = u_flush, .probe = 0,
};

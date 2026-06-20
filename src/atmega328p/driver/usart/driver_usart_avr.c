/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_usart_avr.c
 * \brief ATmega USART0, polled. Baud from F_CPU (16x mode), 8N1.
 */
#include "mcu.h"          /* <avr/io.h> */
#include "driver_usart_avr.h"

static bl_status_t u_init(const transport_cfg_t *cfg)
{
    uint32_t baud = cfg->bitrate ? cfg->bitrate : 115200u;
    uint16_t ubrr = (uint16_t)((F_CPU / (16UL * baud)) - 1UL);
    UBRR0H = (uint8_t)(ubrr >> 8);
    UBRR0L = (uint8_t)ubrr;
    UCSR0B = (1 << RXEN0) | (1 << TXEN0);
    UCSR0C = (1 << UCSZ01) | (1 << UCSZ00);     /* 8N1 */
    return BL_OK;
}

static bool u_data_ready(void) { return (UCSR0A & (1 << RXC0)) != 0; }

static int u_getc(void)
{
    if (!(UCSR0A & (1 << RXC0))) return -1;
    return (int)UDR0;
}

static bl_status_t u_putc(uint8_t c)
{
    while (!(UCSR0A & (1 << UDRE0))) { }
    UDR0 = c;
    return BL_OK;
}

static void u_flush(void) { while (!(UCSR0A & (1 << TXC0))) { } }

const transport_drv_t avr_usart = {
    .name = "usart", .init = u_init, .getc = u_getc, .putc = u_putc,
    .data_ready = u_data_ready, .flush = u_flush, .probe = 0,
};

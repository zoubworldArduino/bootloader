/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_usart_xmega.c
 * \brief ATxmega USARTC0, polled, 8N1.
 *
 * Pin mux (fixed by the XMEGA port architecture, shared by the whole TQFP/QFN-64-1
 * group): USARTC0 lives on PORTC — PC3 = TXD0 (output), PC2 = RXD0 (input).
 *
 * Clock: at reset the XMEGA runs on the 2 MHz internal RC oscillator. We keep that
 * default (no PLL/32 MHz switch) to stay simple and identical across all parts;
 * F_CPU is passed by the build (-DF_CPU=2000000UL). Baud uses BSCALE = 0, 16x
 * sampling (CLK2X = 0): BSEL = F_CPU / (16 * baud) - 1.
 */
#include "mcu.h"          /* <avr/io.h> → USARTC0, PORTC */
#include "driver_usart_xmega.h"

#define XMEGA_USART   USARTC0

static bl_status_t u_init(const transport_cfg_t *cfg)
{
    uint32_t baud = cfg->bitrate ? cfg->bitrate : 9600u;
    uint16_t bsel = (uint16_t)((F_CPU / (16UL * baud)) - 1UL);

    /* PC3 = TXD0 output high (idle), PC2 = RXD0 input. */
    PORTC.OUTSET = (1 << 3);
    PORTC.DIRSET = (1 << 3);
    PORTC.DIRCLR = (1 << 2);

    XMEGA_USART.BAUDCTRLA = (uint8_t)(bsel & 0xFFu);
    XMEGA_USART.BAUDCTRLB = (uint8_t)((bsel >> 8) & 0x0Fu);          /* BSCALE = 0 */

    /* Async, 8 data bits, no parity, 1 stop bit (8N1). */
    XMEGA_USART.CTRLC = (uint8_t)(USART_CMODE_ASYNCHRONOUS_gc |
                                  USART_PMODE_DISABLED_gc |
                                  USART_CHSIZE_8BIT_gc);
    XMEGA_USART.CTRLB = (uint8_t)(USART_RXEN_bm | USART_TXEN_bm);
    return BL_OK;
}

static bool u_data_ready(void) { return (XMEGA_USART.STATUS & USART_RXCIF_bm) != 0; }

static int u_getc(void)
{
    if (!(XMEGA_USART.STATUS & USART_RXCIF_bm)) return -1;
    return (int)XMEGA_USART.DATA;
}

static bl_status_t u_putc(uint8_t c)
{
    while (!(XMEGA_USART.STATUS & USART_DREIF_bm)) { }
    XMEGA_USART.DATA = c;
    return BL_OK;
}

static void u_flush(void)
{
    while (!(XMEGA_USART.STATUS & USART_TXCIF_bm)) { }
    XMEGA_USART.STATUS = USART_TXCIF_bm;                 /* clear TXCIF (write-1) */
}

const transport_drv_t xmega_usart = {
    .name = "usart", .init = u_init, .getc = u_getc, .putc = u_putc,
    .data_ready = u_data_ready, .flush = u_flush, .probe = 0,
};

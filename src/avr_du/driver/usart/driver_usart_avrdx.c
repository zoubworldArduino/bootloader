/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_usart_avrdx.c
 * \brief Modern-AVR (AVR Dx) USART0 transport. Registers are the AVRxt style
 *        (USART0.CTRLA/B/C, BAUD, STATUS, TXDATAL/RXDATAL) — unlike the classic
 *        ATmega UDR0/UCSR0n. Normal mode (16x): BAUD = (64*F_CPU)/(16*baud).
 *        Default pins PA0=TXD, PA1=RXD. F_CPU comes from the build (-DF_CPU).
 */
#include "mcu.h"
#include "config.h"
#include "driver_usart_avrdx.h"

static bl_status_t usart_init(const transport_cfg_t *cfg)
{
    uint32_t baud = cfg->bitrate ? cfg->bitrate : 115200u;

    PORTA.DIRSET = (1u << 0);                 /* PA0 = TXD output */
    PORTA.DIRCLR = (1u << 1);                 /* PA1 = RXD input  */

    USART0.BAUD = (uint16_t)((4UL * (uint32_t)F_CPU) / baud);   /* normal mode */
    USART0.CTRLC = USART_CHSIZE_8BIT_gc;      /* 8N1 (parity none, 1 stop default) */
    USART0.CTRLB = USART_RXEN_bm | USART_TXEN_bm;
    return BL_OK;
}

static bool usart_data_ready(void) { return (USART0.STATUS & USART_RXCIF_bm) != 0; }
static int  usart_getc(void)
{
    if (!(USART0.STATUS & USART_RXCIF_bm)) return -1;
    return (int)USART0.RXDATAL;
}
static bl_status_t usart_putc(uint8_t c)
{
    while (!(USART0.STATUS & USART_DREIF_bm)) { }
    USART0.TXDATAL = c;
    return BL_OK;
}
static void usart_flush(void)
{
    while (!(USART0.STATUS & USART_TXCIF_bm)) { }
    USART0.STATUS = USART_TXCIF_bm;           /* clear TX-complete flag */
}

const transport_drv_t avrdx_usart0 = {
    .name = "usart", .init = usart_init, .getc = usart_getc, .putc = usart_putc,
    .data_ready = usart_data_ready, .flush = usart_flush, .probe = 0,
};

/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_eusart_pic18.c
 * \brief PIC18F46K50 EUSART1 asynchronous transport, polled. UNVERIFIED (see README).
 *
 * Async 8N1. With BRG16=1 and BRGH=1 the divisor is SPBRGH:SPBRG = Fosc/(4*baud) - 1,
 * which gives the lowest error at the usual bootloader rates. TX = RC6, RX = RC7.
 */
#include "pic18f46k50_regs.h"
#include "config.h"
#include "driver_eusart_pic18.h"

static bl_status_t e_init(const transport_cfg_t *cfg)
{
    uint32_t baud = cfg->bitrate ? cfg->bitrate : BL_UART_BAUD;
    uint16_t div  = (uint16_t)((BL_UART_FOSC / (4u * baud)) - 1u);   /* BRG16+BRGH */

    /* RX (RC7) input, TX (RC6) input — the EUSART overrides the drivers once on. */
    TRISC |= (uint8_t)((1u << 6) | (1u << 7));

    BAUDCON = BAUDCON_BRG16;
    SPBRG   = (uint8_t)(div & 0xFFu);
    SPBRGH  = (uint8_t)((div >> 8) & 0xFFu);

    TXSTA = (uint8_t)(TXSTA_TXEN | TXSTA_BRGH);     /* async, high-speed, TX on   */
    RCSTA = (uint8_t)(RCSTA_SPEN | RCSTA_CREN);     /* port on, continuous RX     */
    return BL_OK;
}

static bool e_data_ready(void) { return (PIR1 & PIR1_RCIF) != 0; }

static int e_getc(void)
{
    if (!(PIR1 & PIR1_RCIF)) return -1;
    /* Clear a sticky overrun by toggling CREN, else RX stalls. */
    if (RCSTA & RCSTA_OERR) {
        RCSTA &= (uint8_t)~RCSTA_CREN;
        RCSTA |= RCSTA_CREN;
        return -1;
    }
    return (int)RCREG;          /* reading RCREG clears RCIF */
}

static bl_status_t e_putc(uint8_t c)
{
    while (!(PIR1 & PIR1_TXIF)) { }   /* TXREG empty? */
    TXREG = c;
    return BL_OK;
}

static void e_flush(void) { while (!(TXSTA & TXSTA_TRMT)) { } }   /* shift reg empty */

const transport_drv_t pic18_eusart = {
    .name = "eusart", .init = e_init, .getc = e_getc, .putc = e_putc,
    .data_ready = e_data_ready, .flush = e_flush, .probe = 0,
};

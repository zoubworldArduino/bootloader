/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_eusart_pic16.c
 * \brief PIC16F1xxxx EUSART1 asynchronous transport, polled. Async 8N1.
 *
 * With BRG16=1 and BRGH=1 the divisor is SP1BRGH:SP1BRGL = Fosc/(4*baud) - 1, the
 * lowest-error setting at the usual bootloader rates. Pins: TX = RC6, RX = RC7,
 * connected through PPS (RX1PPS <- RC7; RC6PPS <- TX1 source). The RX-ready and
 * TX-empty interrupt flags live in different PIR registers per sub-family, abstracted
 * by PIC16_UART_PIR / PIC16_UART_RCIF / PIC16_UART_TXIF (see pic16f1_regs.h).
 */
#include "pic16f1_regs.h"
#include "config.h"
#include "driver_eusart_pic16.h"

/* Default pin setup: TX=RC6, RX=RC7 routed through PPS. Parts without a PPS matrix
 * (older PIC16F1, fixed/APFCON EUSART pins) override BL_UART_PIN_SETUP in their
 * config.h to drive the correct fixed pins instead. */
#ifndef BL_UART_PIN_SETUP
#  define BL_UART_PIN_SETUP() do {                       \
       ANSELC &= (uint8_t)~((1u << 6) | (1u << 7));      \
       TRISC  |= (uint8_t)(1u << 7);   /* RX (RC7) in  */\
       TRISC  &= (uint8_t)~(1u << 6);  /* TX (RC6) out */\
       RX1PPS  = 0x17u;                /* RC7 -> RX1   */\
       RC6PPS  = PIC16_UART_TX1_SRC;   /* RC6 <- TX1   */\
     } while (0)
#endif

static bl_status_t e_init(const transport_cfg_t *cfg)
{
    uint32_t baud = cfg->bitrate ? cfg->bitrate : BL_UART_BAUD;
    uint16_t div  = (uint16_t)((BL_UART_FOSC / (4u * baud)) - 1u);   /* BRG16+BRGH */

    BL_UART_PIN_SETUP();

    BAUD1CON = BAUDCON_BRG16;
    SP1BRGL  = (uint8_t)(div & 0xFFu);
    SP1BRGH  = (uint8_t)((div >> 8) & 0xFFu);

    TX1STA = (uint8_t)(TXSTA_TXEN | TXSTA_BRGH);    /* async, high-speed, TX on */
    RC1STA = (uint8_t)(RCSTA_SPEN | RCSTA_CREN);    /* port on, continuous RX   */
    return BL_OK;
}

static bool e_data_ready(void) { return (PIC16_UART_PIR & PIC16_UART_RCIF) != 0; }

static int e_getc(void)
{
    if (!(PIC16_UART_PIR & PIC16_UART_RCIF)) return -1;
    /* Clear a sticky overrun by toggling CREN, else RX stalls. */
    if (RC1STA & RCSTA_OERR) {
        RC1STA &= (uint8_t)~RCSTA_CREN;
        RC1STA |= RCSTA_CREN;
        return -1;
    }
    return (int)RC1REG;         /* reading RC1REG clears RC1IF */
}

static bl_status_t e_putc(uint8_t c)
{
    while (!(PIC16_UART_PIR & PIC16_UART_TXIF)) { }   /* TX1REG empty? */
    TX1REG = c;
    return BL_OK;
}

static void e_flush(void) { while (!(TX1STA & TXSTA_TRMT)) { } }   /* shift reg empty */

const transport_drv_t pic16_eusart = {
    .name = "eusart", .init = e_init, .getc = e_getc, .putc = e_putc,
    .data_ready = e_data_ready, .flush = e_flush, .probe = 0,
};

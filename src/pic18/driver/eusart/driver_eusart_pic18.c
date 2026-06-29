/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_eusart_pic18.c
 * \brief PIC18 async-serial transport, polled — generalized over three serial IPs.
 *        UNVERIFIED (no PIC18 hardware here — see README.md).
 *
 *   CLASSIC          (PIC18F45/46K50) : EUSART1, fixed pins (TX=RC6, RX=RC7), PIR1.
 *   PIC18_UART_EUSART_PPS (K40, Q10)  : legacy EUSART1 but with PPS pin-mux + PIR3.
 *   PIC18_UART_U1         (K42, Q43)  : the new "UART" peripheral (U1CON0/1, U1BRGL:H,
 *                                       U1TXB/U1RXB, U1FIFO) with PPS.
 *
 * All three: 8N1, polled. The PPS variants route TX onto RC6 and RX onto RC7 (the
 * RX PPS *input* code RC7 = 0x17 is from the DFP; the TX PPS *output* source code is
 * a datasheet value, PIC18_UART_TXPPS_SRC). With the high-speed baud generator the
 * divisor is Fosc/(4*baud) - 1 for every variant.
 */
#include "pic18_regs.h"
#include "config.h"
#include "driver_eusart_pic18.h"

#if defined(PIC18_UART_EUSART1)
/* ---- fixed-pin EUSART1, suffix-1 SFR names (K22/K80/K90, J-series, legacy 65xx/8xxx)
 *      TX=RC6, RX=RC7, no PPS. RC1IF/TX1IF in PIR1 bit5/bit4. 16-bit BRG when
 *      PIC18_UART_HAS_BAUDCON (BAUDCON1+SPBRGH1), else 8-bit SPBRG1 with BRGH. ------- */
static bl_status_t e_init(const transport_cfg_t *cfg)
{
    uint32_t baud = cfg->bitrate ? cfg->bitrate : BL_UART_BAUD;

    TRISC |= (uint8_t)((1u << 6) | (1u << 7));      /* the EUSART drives RC6/RC7 */
#if defined(PIC18_UART_HAS_BAUDCON)
    uint16_t div = (uint16_t)((BL_UART_FOSC / (4u * baud)) - 1u);   /* BRG16+BRGH */
    BAUDCON1 = BAUDCON_BRG16;
    SPBRG1   = (uint8_t)(div & 0xFFu);
    SPBRGH1  = (uint8_t)((div >> 8) & 0xFFu);
#else
    uint8_t div = (uint8_t)((BL_UART_FOSC / (16u * baud)) - 1u);    /* 8-bit, BRGH */
    SPBRG1   = div;
#endif
    TXSTA1 = (uint8_t)(TXSTA_TXEN | TXSTA_BRGH);
    RCSTA1 = (uint8_t)(RCSTA_SPEN | RCSTA_CREN);
    return BL_OK;
}
static bool e_data_ready(void) { return (PIR1 & PIR1_RCIF) != 0; }
static int e_getc(void)
{
    if (!(PIR1 & PIR1_RCIF)) return -1;
    if (RCSTA1 & RCSTA_OERR) { RCSTA1 &= (uint8_t)~RCSTA_CREN; RCSTA1 |= RCSTA_CREN; return -1; }
    return (int)RCREG1;
}
static bl_status_t e_putc(uint8_t c) { while (!(PIR1 & PIR1_TXIF)) { } TXREG1 = c; return BL_OK; }
static void e_flush(void) { while (!(TXSTA1 & TXSTA_TRMT)) { } }

#elif !defined(PIC18_UART_EUSART_PPS) && !defined(PIC18_UART_U1)
/* ----------------------- CLASSIC EUSART1 (PIC18F45/46K50) ------------------- */
static bl_status_t e_init(const transport_cfg_t *cfg)
{
    uint32_t baud = cfg->bitrate ? cfg->bitrate : BL_UART_BAUD;
    uint16_t div  = (uint16_t)((BL_UART_FOSC / (4u * baud)) - 1u);   /* BRG16+BRGH */

    TRISC |= (uint8_t)((1u << 6) | (1u << 7));
    BAUDCON = BAUDCON_BRG16;
    SPBRG   = (uint8_t)(div & 0xFFu);
    SPBRGH  = (uint8_t)((div >> 8) & 0xFFu);
    TXSTA = (uint8_t)(TXSTA_TXEN | TXSTA_BRGH);
    RCSTA = (uint8_t)(RCSTA_SPEN | RCSTA_CREN);
    return BL_OK;
}
static bool e_data_ready(void) { return (PIR1 & PIR1_RCIF) != 0; }
static int e_getc(void)
{
    if (!(PIR1 & PIR1_RCIF)) return -1;
    if (RCSTA & RCSTA_OERR) { RCSTA &= (uint8_t)~RCSTA_CREN; RCSTA |= RCSTA_CREN; return -1; }
    return (int)RCREG;
}
static bl_status_t e_putc(uint8_t c) { while (!(PIR1 & PIR1_TXIF)) { } TXREG = c; return BL_OK; }
static void e_flush(void) { while (!(TXSTA & TXSTA_TRMT)) { } }

#elif defined(PIC18_UART_EUSART_PPS)
/* -------------------- legacy EUSART1 + PPS (K40, Q10) ---------------------- */
static bl_status_t e_init(const transport_cfg_t *cfg)
{
    uint32_t baud = cfg->bitrate ? cfg->bitrate : BL_UART_BAUD;
    uint16_t div  = (uint16_t)((BL_UART_FOSC / (4u * baud)) - 1u);

#ifndef PIC18_UART_NO_ANSELC
    ANSELC &= (uint8_t)~((1u << 6) | (1u << 7));   /* RC6/RC7 digital */
#endif
    TRISC  &= (uint8_t)~(1u << 6);                  /* RC6 = TX output */
    TRISC  |= (uint8_t)(1u << 7);                   /* RC7 = RX input  */
    RX1PPS  = PIC18_UART_RXPPS_RC7;                 /* EUSART1 RX <- RC7 */
    RC6PPS  = PIC18_UART_TXPPS_SRC;                 /* RC6 <- TX1/CK1    */

    BAUD1CON = BAUDCON_BRG16;
    SP1BRGL  = (uint8_t)(div & 0xFFu);
    SP1BRGH  = (uint8_t)((div >> 8) & 0xFFu);
    TX1STA = (uint8_t)(TXSTA_TXEN | TXSTA_BRGH);
    RC1STA = (uint8_t)(RCSTA_SPEN | RCSTA_CREN);
    return BL_OK;
}
static bool e_data_ready(void) { return (PIR3 & PIC18_E_RCIF) != 0; }
static int e_getc(void)
{
    if (!(PIR3 & PIC18_E_RCIF)) return -1;
    if (RC1STA & RCSTA_OERR) { RC1STA &= (uint8_t)~RCSTA_CREN; RC1STA |= RCSTA_CREN; return -1; }
    return (int)RC1REG;
}
static bl_status_t e_putc(uint8_t c) { while (!(PIR3 & PIC18_E_TXIF)) { } TX1REG = c; return BL_OK; }
static void e_flush(void) { while (!(TX1STA & TXSTA_TRMT)) { } }

#else  /* PIC18_UART_U1 */
/* ----------------------- new "UART" U1 + PPS (K42, Q43) -------------------- */
static bl_status_t e_init(const transport_cfg_t *cfg)
{
    uint32_t baud = cfg->bitrate ? cfg->bitrate : BL_UART_BAUD;
    uint16_t div  = (uint16_t)((BL_UART_FOSC / (4u * baud)) - 1u);   /* BRGS=1 */

#ifndef PIC18_UART_NO_ANSELC
    ANSELC &= (uint8_t)~((1u << 6) | (1u << 7));
#endif
    TRISC  &= (uint8_t)~(1u << 6);                  /* RC6 = TX output */
    TRISC  |= (uint8_t)(1u << 7);                   /* RC7 = RX input  */
    U1RXPPS = PIC18_UART_RXPPS_RC7;                 /* U1RX <- RC7 */
    RC6PPS  = PIC18_UART_TXPPS_SRC;                 /* RC6 <- U1TX */

    U1BRGL = (uint8_t)(div & 0xFFu);
    U1BRGH = (uint8_t)((div >> 8) & 0xFFu);
    U1CON0 = (uint8_t)(U1CON0_BRGS | U1CON0_TXEN | U1CON0_RXEN);   /* MODE=0: 8N1 */
    U1CON1 = U1CON1_ON;
    return BL_OK;
}
static bool e_data_ready(void) { return (U1FIFO & U1FIFO_RXBE) == 0; }
static int e_getc(void)
{
    if (U1FIFO & U1FIFO_RXBE) return -1;            /* RX buffer empty */
    if (U1ERRIR & U1ERRIR_RXFOIF) U1ERRIR &= (uint8_t)~U1ERRIR_RXFOIF;
    return (int)U1RXB;
}
static bl_status_t e_putc(uint8_t c) { while (!(U1FIFO & U1FIFO_TXBE)) { } U1TXB = c; return BL_OK; }
static void e_flush(void) { while (!(U1FIFO & U1FIFO_TXBE)) { } }

#endif

const transport_drv_t pic18_eusart = {
    .name = "eusart", .init = e_init, .getc = e_getc, .putc = e_putc,
    .data_ready = e_data_ready, .flush = e_flush, .probe = 0,
};

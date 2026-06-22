/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_uart_dspic33ak.c
 * \brief dsPIC33AK UART1 transport (dsPIC33A core), polled. Uses the NEW UART block
 *        (UxCON / UxSTAT / UxBRG / UxRXB / UxTXB), NOT the legacy U1MODE/U1STA.
 *
 *  - U1CON.MODE[3:0] = 0 → asynchronous 8-bit, no parity, 1 stop.
 *  - U1BRG = Fcy/baud - 1 (BRGS=0, /16). Fcy = BL_UART_FCY.
 *  - Enable: set TXEN/RXEN, then ON.
 *  - TX: wait while U1STAT.TXBF (buffer full), write U1TXB.
 *  - RX: data available when !U1STAT.RXBE (buffer empty); read U1RXB.
 *
 * PPS (Peripheral Pin Select) routing of U1RX/U1TX is a board-specific TODO: the
 * dsPIC33AK muxes UART pins through RPINRx/RPORx (with the IOLOCK unlock). The
 * default config maps nothing, so on hardware the pins must be assigned first.
 *
 * ⚠️ HARDWARE-PLAUSIBLE, NOT silicon-verified. Compiles/links under XC-DSC.
 */
#include "dspic33ak_regs.h"
#include "config.h"
#include "driver_uart_dspic33ak.h"

static bl_status_t u_init(const transport_cfg_t *cfg)
{
    uint32_t baud = cfg->bitrate ? cfg->bitrate : BL_UART_BAUD;
    DSP_U1CON = 0u;                                  /* disable, MODE=0 async 8N1 */
    DSP_U1BRG = (uint32_t)((BL_UART_FCY / baud) - 1u);
    DSP_U1CON = DSP_U1CON_TXEN | DSP_U1CON_RXEN;     /* enable TX + RX            */
    DSP_U1CON |= DSP_U1CON_ON;                        /* turn the module on        */
    return BL_OK;
}

static bool u_data_ready(void) { return (DSP_U1STAT & DSP_U1STAT_RXBE) == 0; }

static int u_getc(void)
{
    if (DSP_U1STAT & DSP_U1STAT_RXBE) return -1;     /* RX buffer empty           */
    return (int)(DSP_U1RXB & 0xFFu);
}

static bl_status_t u_putc(uint8_t c)
{
    while (DSP_U1STAT & DSP_U1STAT_TXBF) { }         /* wait: TX buffer not full  */
    DSP_U1TXB = (uint32_t)c;
    return BL_OK;
}

static void u_flush(void) { while (!(DSP_U1STAT & DSP_U1STAT_TXMTIF)) { } }

const transport_drv_t dspic_uart = {
    .name = "uart", .init = u_init, .getc = u_getc, .putc = u_putc,
    .data_ready = u_data_ready, .flush = u_flush, .probe = 0,
};

/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_uart_dspic33ch.c
 * \brief dsPIC33CH UART1 transport (16-bit DSC), polled. UNVERIFIED — no XC16 here
 *        (see src/dspic/README). PPS (Peripheral Pin Select) routing of U1RX/U1TX is
 *        a TODO: dsPIC33CH muxes UART pins through RPINRx/RPORx, which need the board
 *        pin map (and, on a real build, the IOLOCK unlock). The default config maps
 *        nothing, so on hardware the pins must be assigned before use.
 */
#include "dspic33ch_regs.h"
#include "config.h"
#include "driver_uart_dspic33ch.h"

static bl_status_t u_init(const transport_cfg_t *cfg)
{
    uint32_t baud = cfg->bitrate ? cfg->bitrate : BL_UART_BAUD;
    /* BRGH=1 (high-speed): BRG = Fcy/(4*baud) - 1. Fcy = BL_UART_FCY. */
    DSP_U1MODE = 0u;                                  /* disable while configuring */
    DSP_U1BRG  = (uint16_t)((BL_UART_FCY / (4u * baud)) - 1u);
    DSP_U1MODE = DSP_U1MODE_BRGH;                     /* 8N1, BRGH high-speed      */
    DSP_U1STA  = DSP_U1STA_UTXEN;                     /* enable transmitter        */
    DSP_U1MODE |= DSP_U1MODE_UARTEN;                  /* enable UART               */
    return BL_OK;
}

static bool u_data_ready(void) { return (DSP_U1STA & DSP_U1STA_URXDA) != 0; }

static int u_getc(void)
{
    if (!(DSP_U1STA & DSP_U1STA_URXDA)) return -1;
    return (int)(DSP_U1RXREG & 0xFFu);
}

static bl_status_t u_putc(uint8_t c)
{
    while (DSP_U1STA & DSP_U1STA_UTXBF) { }           /* wait: TX buffer not full  */
    DSP_U1TXREG = (uint16_t)c;
    return BL_OK;
}

static void u_flush(void) { while (!(DSP_U1STA & DSP_U1STA_TRMT)) { } }

const transport_drv_t dspic_uart = {
    .name = "uart", .init = u_init, .getc = u_getc, .putc = u_putc,
    .data_ready = u_data_ready, .flush = u_flush, .probe = 0,
};

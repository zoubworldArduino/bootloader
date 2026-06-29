/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_uart_dspic33ck.c
 * \brief dsPIC33CK UART1 transport (16-bit DSC), polled — the NEW high-baud UART IP
 *        (not the classic U1MODE/U1STA block). Async 8N1, MOD[3:0]=0. FIFO status lives
 *        in U1STAH (URXBE / UTXBF). PPS routing of U1RX/U1TX (RPINRx/RPORx) is a TODO:
 *        it needs the board pin map + the IOLOCK unlock; the default config maps nothing.
 */
#include "dspic33ck_regs.h"
#include "config.h"
#include "driver_uart_dspic33ck.h"

static bl_status_t u_init(const transport_cfg_t *cfg)
{
    uint32_t baud = cfg->bitrate ? cfg->bitrate : BL_UART_BAUD;
    /* New UART, BRGH=1 (high-speed): BRG = Fcy/(4*baud) - 1. Fcy = BL_UART_FCY. */
    DSP_U1MODE  = 0u;                                 /* disable while configuring */
    DSP_U1MODEH = 0u;                                 /* 1 stop bit, no flow ctrl  */
    DSP_U1BRG   = (uint16_t)((BL_UART_FCY / (4u * baud)) - 1u);
    DSP_U1MODE  = DSP_U1MODE_BRGH | DSP_U1MODE_UTXEN | DSP_U1MODE_URXEN;
    DSP_U1MODE |= DSP_U1MODE_UARTEN;                  /* enable UART               */
    return BL_OK;
}

static bool u_data_ready(void) { return (DSP_U1STAH & DSP_U1STAH_URXBE) == 0; }

static int u_getc(void)
{
    if (DSP_U1STAH & DSP_U1STAH_URXBE) return -1;     /* RX buffer empty           */
    return (int)(DSP_U1RXREG & 0xFFu);
}

static bl_status_t u_putc(uint8_t c)
{
    while (DSP_U1STAH & DSP_U1STAH_UTXBF) { }         /* wait: TX buffer not full  */
    DSP_U1TXREG = (uint16_t)c;
    return BL_OK;
}

static void u_flush(void) { while (!(DSP_U1STA & DSP_U1STA_TRMT)) { } }

const transport_drv_t dspic_uart = {
    .name = "uart", .init = u_init, .getc = u_getc, .putc = u_putc,
    .data_ready = u_data_ready, .flush = u_flush, .probe = 0,
};

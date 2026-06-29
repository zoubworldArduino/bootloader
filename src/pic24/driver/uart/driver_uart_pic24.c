/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_uart_pic24.c
 * \brief PIC24F/H/E UART1 transport (16-bit), polled. UNVERIFIED — built with XC16 but
 *        not run on silicon (see src/pic24/README). On the PPS-capable parts (most
 *        PIC24FJ GA/GB and all PIC24E) the U1RX/U1TX pins must be mapped through
 *        RPINRx/RPORx first (board-specific, needs the IOLOCK unlock) — a TODO. The
 *        fixed-pin legacy PIC24F/H parts route UART1 to dedicated pins.
 */
#include "pic24_regs.h"
#include "config.h"
#include "driver_uart_pic24.h"

static bl_status_t u_init(const transport_cfg_t *cfg)
{
    uint32_t baud = cfg->bitrate ? cfg->bitrate : BL_UART_BAUD;
    /* BRGH=1 (high-speed): BRG = Fcy/(4*baud) - 1. Fcy = BL_UART_FCY. */
    PIC24_U1MODE = 0u;                                /* disable while configuring */
    PIC24_U1BRG  = (uint16_t)((BL_UART_FCY / (4u * baud)) - 1u);
    PIC24_U1MODE = PIC24_U1MODE_BRGH;                 /* 8N1, BRGH high-speed      */
    PIC24_U1STA  = PIC24_U1STA_UTXEN;                 /* enable transmitter        */
    PIC24_U1MODE |= PIC24_U1MODE_UARTEN;              /* enable UART               */
    return BL_OK;
}

static bool u_data_ready(void) { return (PIC24_U1STA & PIC24_U1STA_URXDA) != 0; }

static int u_getc(void)
{
    if (!(PIC24_U1STA & PIC24_U1STA_URXDA)) return -1;
    return (int)(PIC24_U1RXREG & 0xFFu);
}

static bl_status_t u_putc(uint8_t c)
{
    while (PIC24_U1STA & PIC24_U1STA_UTXBF) { }       /* wait: TX buffer not full  */
    PIC24_U1TXREG = (uint16_t)c;
    return BL_OK;
}

static void u_flush(void) { while (!(PIC24_U1STA & PIC24_U1STA_TRMT)) { } }

const transport_drv_t pic24_uart = {
    .name = "uart", .init = u_init, .getc = u_getc, .putc = u_putc,
    .data_ready = u_data_ready, .flush = u_flush, .probe = 0,
};

/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_uart_pic32mx.c
 * \brief PIC32MX795F512L UART1 transport (MIPS32 M4K), polled TX/RX.
 *
 * Baud (BRGH=1, high-speed): U1BRG = FPB/(16*baud) - 1 with BRGH=0 (÷16), or
 * FPB/(4*baud) - 1 with BRGH=1 (÷4). We use the standard ÷16 divisor for robustness
 * at low FPB. FPB = PIC32_PBCLK (FRC 8 MHz default — see config.h / regs header).
 *
 * On the 795F512L, U1RX/U1TX are fixed-function pins (no PPS on this MX generation),
 * so no pin-mux unlock is needed — enabling the module routes the pins.
 */
#include "pic32mx_regs.h"
#include "config.h"
#include "driver_uart_pic32mx.h"

static bl_status_t u_init(const transport_cfg_t *cfg)
{
    uint32_t baud = cfg->bitrate ? cfg->bitrate : BL_UART_BAUD;
    U1MODE = 0u;                                   /* disable while configuring  */
    U1BRG  = (PIC32_PBCLK / (16u * baud)) - 1u;    /* BRGH=0, ÷16, 8N1           */
    U1STA  = PIC32_U1STA_UTXEN | PIC32_U1STA_URXEN;/* enable TX + RX             */
    U1MODE = PIC32_U1MODE_ON;                      /* enable UART (8N1, BRGH=0)  */
    return BL_OK;
}

static bool u_data_ready(void) { return (U1STA & PIC32_U1STA_URXDA) != 0u; }

static int u_getc(void)
{
    if (!(U1STA & PIC32_U1STA_URXDA)) return -1;
    return (int)(U1RXREG & 0xFFu);
}

static bl_status_t u_putc(uint8_t c)
{
    while (U1STA & PIC32_U1STA_UTXBF) { }          /* wait: TX buffer not full   */
    U1TXREG = (uint32_t)c;
    return BL_OK;
}

static void u_flush(void) { while (!(U1STA & PIC32_U1STA_TRMT)) { } }

const transport_drv_t pic32_uart = {
    .name = "uart", .init = u_init, .getc = u_getc, .putc = u_putc,
    .data_ready = u_data_ready, .flush = u_flush, .probe = 0,
};

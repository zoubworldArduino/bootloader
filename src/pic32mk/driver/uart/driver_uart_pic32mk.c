/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_uart_pic32mk.c
 * \brief PIC32MK1024MCF064 UART1 transport (MIPS32 microAptiv), polled TX/RX.
 *
 * Baud (BRGH=0, ÷16): U1BRG = FPB/(16*baud) - 1. FPB = PIC32_PBCLK (the peripheral
 * bus that clocks the UARTs — FRC 8 MHz default, see config.h / regs header).
 *
 * Like PIC32MZ (and unlike the fixed-function PIC32MX795), PIC32MK routes UART RX/TX
 * through the Peripheral Pin Select (PPS) matrix, so we (1) run the SYSKEY unlock,
 * (2) clear CFGCON.IOLOCK, (3) point U1RXR at the chosen input pin and program the TX
 * pin's RPnnR output register with the U1TX function code (1), then re-lock. The
 * concrete pin choices (BL_U1RX_PPS_VAL / BL_U1TX_PPS_REG) are board-specific
 * PLACEHOLDERs in config.h.
 */
#include "pic32mk_regs.h"
#include "config.h"
#include "driver_uart_pic32mk.h"

/* PPS unlock/relock = the same SYSKEY system-unlock used for resets. */
static void pps_unlock(void)
{
    SYSKEY = 0u;
    SYSKEY = 0xAA996655u;
    SYSKEY = 0x556699AAu;
    CFGCON &= ~(1u << _CFGCON_IOLOCK_POSITION);    /* clear IOLOCK: allow remap */
}
static void pps_lock(void)
{
    CFGCON |= (1u << _CFGCON_IOLOCK_POSITION);      /* set IOLOCK: freeze map   */
    SYSKEY = 0u;
}

static bl_status_t u_init(const transport_cfg_t *cfg)
{
    uint32_t baud = cfg->bitrate ? cfg->bitrate : BL_UART_BAUD;

    pps_unlock();
    U1RXR = BL_U1RX_PPS_VAL;        /* PLACEHOLDER: input-pin select for U1RX   */
    BL_U1TX_PPS_REG = BL_U1TX_PPS_VAL; /* PLACEHOLDER: route U1TX onto its pin   */
    pps_lock();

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

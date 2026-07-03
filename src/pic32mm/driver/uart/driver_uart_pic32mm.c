/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_uart_pic32mm.c
 * \brief PIC32MM (GPM/GPL) UART1 transport (MIPS32 microAptiv UC), polled TX/RX.
 *
 * Baud (BRGH=0, ÷16): U1BRG = FPB/(16*baud) - 1. FPB = PIC32_PBCLK (the peripheral
 * bus that clocks the UARTs — FRC 8 MHz default, see config.h / regs header).
 *
 * PIC32MM uses the PIC24/dsPIC-style PPS matrix (RPINRx inputs, RPORx outputs, RPCON
 * lock) rather than the PIC32MX/MZ U1RXR/RPnnR + CFGCON.IOLOCK scheme: (1) run the
 * SYSKEY unlock, (2) clear RPCON.IOLOCK, (3) point the U1RX input-select register at
 * the chosen input pin and program the TX pin's RPORx field with the U1TX function
 * code, then re-lock. The concrete pin choices (BL_U1RX_PPS_* / BL_U1TX_PPS_*) are
 * board-specific PLACEHOLDERs in config.h.
 */
#include "pic32mm_regs.h"
#include "config.h"
#include "driver_uart_pic32mm.h"

/* PPS unlock/relock = the same SYSKEY system-unlock used for resets. */
static void pps_unlock(void)
{
    SYSKEY = 0u;
    SYSKEY = 0xAA996655u;
    SYSKEY = 0x556699AAu;
    RPCONbits.IOLOCK = 0;                          /* clear IOLOCK: allow remap */
}
static void pps_lock(void)
{
    RPCONbits.IOLOCK = 1;                          /* set IOLOCK: freeze map   */
    SYSKEY = 0u;
}

static bl_status_t u_init(const transport_cfg_t *cfg)
{
    uint32_t baud = cfg->bitrate ? cfg->bitrate : BL_UART_BAUD;

    pps_unlock();
    BL_U1RX_PPS_REG = BL_U1RX_PPS_VAL; /* PLACEHOLDER: RPINRx U1RXR = input pin  */
    BL_U1TX_PPS_REG = BL_U1TX_PPS_VAL; /* PLACEHOLDER: RPORx RPnR = U1TX code     */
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

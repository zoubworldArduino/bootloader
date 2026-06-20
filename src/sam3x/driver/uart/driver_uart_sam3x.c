/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_uart_sam3x.c
 * \brief SAM3X8E UART, polled. Pins PA8(RX)/PA9(TX) peripheral A; clock + baud from
 *        config (BL_UART_MCK). PMC clock for UART+PIOA enabled in hal_clock_init.
 */
#include "mcu.h"
#include "config.h"
#include "driver_uart_sam3x.h"

static bl_status_t u_init(const transport_cfg_t *cfg)
{
    uint32_t baud = cfg->bitrate ? cfg->bitrate : BL_UART_BAUD;

    /* Route PA8/PA9 to peripheral A (UART RXD/TXD): give pins to the peripheral. */
    PIOA->PIO_PDR = PIO_PA8A_URXD | PIO_PA9A_UTXD;
    PIOA->PIO_ABSR &= ~(uint32_t)(PIO_PA8A_URXD | PIO_PA9A_UTXD);

    UART->UART_CR  = UART_CR_RSTRX | UART_CR_RSTTX | UART_CR_RXDIS | UART_CR_TXDIS;
    UART->UART_MR  = UART_MR_PAR_NO;                       /* 8N1, normal */
    UART->UART_BRGR = BL_UART_MCK / (16u * baud);
    UART->UART_CR  = UART_CR_RXEN | UART_CR_TXEN;
    return BL_OK;
}

static bool u_data_ready(void) { return (UART->UART_SR & UART_SR_RXRDY) != 0; }

static int u_getc(void)
{
    if (!(UART->UART_SR & UART_SR_RXRDY)) return -1;
    return (int)(UART->UART_RHR & 0xFF);
}

static bl_status_t u_putc(uint8_t c)
{
    while (!(UART->UART_SR & UART_SR_TXRDY)) { }
    UART->UART_THR = c;
    return BL_OK;
}

static void u_flush(void) { while (!(UART->UART_SR & UART_SR_TXEMPTY)) { } }

const transport_drv_t sam3x_uart = {
    .name = "uart", .init = u_init, .getc = u_getc, .putc = u_putc,
    .data_ready = u_data_ready, .flush = u_flush, .probe = 0,
};

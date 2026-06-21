/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_uart_samv71.c
 * \brief SAMV71 UART0, polled. Pins PA9(URXD0)/PA10(UTXD0) on peripheral A; clock +
 *        baud from config (BL_UART_MCK). PMC clock for UART0+PIOA enabled in
 *        hal_clock_init. Logic identical to the SAM3X UART; the only port difference
 *        is the SAMV71 PIO peripheral mux uses ABCDSR[0]/ABCDSR[1] (two registers)
 *        instead of the SAM3X single ABSR — peripheral A clears both.
 */
#include "mcu.h"
#include "config.h"
#include "driver_uart_samv71.h"

#define UART_RX_PIN  PIO_PA9    /* URXD0, peripheral A */
#define UART_TX_PIN  PIO_PA10   /* UTXD0, peripheral A */

static bl_status_t u_init(const transport_cfg_t *cfg)
{
    uint32_t baud = cfg->bitrate ? cfg->bitrate : BL_UART_BAUD;

    /* Hand PA9/PA10 to the peripheral and select peripheral A (ABCDSR = 00). */
    PIOA->PIO_ABCDSR[0] &= ~(uint32_t)(UART_RX_PIN | UART_TX_PIN);
    PIOA->PIO_ABCDSR[1] &= ~(uint32_t)(UART_RX_PIN | UART_TX_PIN);
    PIOA->PIO_PDR = UART_RX_PIN | UART_TX_PIN;

    UART0->UART_CR  = UART_CR_RSTRX | UART_CR_RSTTX | UART_CR_RXDIS | UART_CR_TXDIS;
    UART0->UART_MR  = UART_MR_PAR_NO;                      /* 8N1, normal */
    UART0->UART_BRGR = BL_UART_MCK / (16u * baud);
    UART0->UART_CR  = UART_CR_RXEN | UART_CR_TXEN;
    return BL_OK;
}

static bool u_data_ready(void) { return (UART0->UART_SR & UART_SR_RXRDY) != 0; }

static int u_getc(void)
{
    if (!(UART0->UART_SR & UART_SR_RXRDY)) return -1;
    return (int)(UART0->UART_RHR & 0xFF);
}

static bl_status_t u_putc(uint8_t c)
{
    while (!(UART0->UART_SR & UART_SR_TXRDY)) { }
    UART0->UART_THR = c;
    return BL_OK;
}

static void u_flush(void) { while (!(UART0->UART_SR & UART_SR_TXEMPTY)) { } }

const transport_drv_t samv71_uart = {
    .name = "uart", .init = u_init, .getc = u_getc, .putc = u_putc,
    .data_ready = u_data_ready, .flush = u_flush, .probe = 0,
};

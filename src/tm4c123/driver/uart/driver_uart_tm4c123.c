/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_uart_tm4c123.c
 * \brief TM4C123 UART0 (PL011-like), polled. UART0 is on PA0 (U0RX) / PA1 (U0TX);
 *        the GPIO PORTA pins are switched to their UART alternate function via
 *        AFSEL + PCTL, then digitally enabled. SYSCTL gates the run-mode clock for
 *        UART0 and PORTA. The baud divider is computed off the 16 MHz PIOSC (the
 *        UART is explicitly clocked from PIOSC via UARTCC): divisor = clk*4 / baud,
 *        IBRD = divisor / 64, FBRD = divisor % 64. TXFF/RXFE flags in UARTFR gate
 *        the polled putc/getc.
 */
#include "mcu.h"
#include "config.h"
#include "driver_uart_tm4c123.h"

static bl_status_t u_init(const transport_cfg_t *cfg)
{
    uint32_t baud = cfg->bitrate ? cfg->bitrate : BL_UART_BAUD;

    /* Gate run-mode clocks: UART0 and GPIO PORTA, then wait until each is ready. */
    SYSCTL_RCGCUART |= SYSCTL_RCGCUART_R0;
    SYSCTL_RCGCGPIO |= SYSCTL_RCGCGPIO_R0;
    while (!(SYSCTL_PRUART & SYSCTL_RCGCUART_R0)) { }
    while (!(SYSCTL_PRGPIO & SYSCTL_RCGCGPIO_R0)) { }

    /* PA0/PA1 -> UART0 alternate function (AFSEL + PCTL nibbles), digital enable. */
    GPIO_AFSEL(GPIOA_BASE) |= (1u << 0) | (1u << 1);
    GPIO_PCTL(GPIOA_BASE)  &= ~0xFFu;
    GPIO_PCTL(GPIOA_BASE)  |= GPIO_PCTL_PA0_U0RX | GPIO_PCTL_PA1_U0TX;
    GPIO_DEN(GPIOA_BASE)   |= (1u << 0) | (1u << 1);

    /* Configure baud off the 16 MHz PIOSC. divisor = (clk * 4) / baud gives the
     * combined integer+fractional value (fraction in units of 1/64).           */
    UART0_CTL = 0u;                                    /* disable while changing */
    UART0_CC  = UART_CC_PIOSC;                         /* clock source = PIOSC   */

    uint32_t div = (TM4C123_PIOSC_HZ * 4u) / baud;
    UART0_IBRD = div / 64u;
    UART0_FBRD = div % 64u;
    UART0_LCRH = UART_LCRH_WLEN_8 | UART_LCRH_FEN;     /* 8N1, FIFOs enabled     */
    UART0_CTL  = UART_CTL_UARTEN | UART_CTL_TXE | UART_CTL_RXE;
    return BL_OK;
}

static bool u_data_ready(void) { return (UART0_FR & UART_FR_RXFE) == 0u; }

static int u_getc(void)
{
    if (UART0_FR & UART_FR_RXFE) return -1;
    return (int)(UART0_DR & 0xFFu);
}

static bl_status_t u_putc(uint8_t c)
{
    while (UART0_FR & UART_FR_TXFF) { }
    UART0_DR = c;
    return BL_OK;
}

static void u_flush(void) { while (UART0_FR & UART_FR_BUSY) { } }

const transport_drv_t tm4c123_uart = {
    .name = "uart", .init = u_init, .getc = u_getc, .putc = u_putc,
    .data_ready = u_data_ready, .flush = u_flush, .probe = 0,
};

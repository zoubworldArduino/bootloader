/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_usart_efm32gg.c
 * \brief EFM32GG UART0 (Silicon Labs), polled async 8N1. LOCATION 1 maps TX=PE0,
 *        RX=PE1. HFPERCLK = HFRCO 14 MHz at reset.
 *
 * Baud: the USART/UART uses a 16x oversampled fractional divider:
 *   CLKDIV = 256 * (fHFPER / (16 * baud) - 1)
 * so the programmed value is (256 * fHFPER) / (16 * baud) - 256.
 */
#include "mcu.h"
#include "config.h"
#include "driver_usart_efm32gg.h"

static bl_status_t u_init(const transport_cfg_t *cfg)
{
    uint32_t baud = cfg->bitrate ? cfg->bitrate : BL_UART_BAUD;

    /* Gate clocks: GPIO (TX pin mux) + UART0. */
    CMU_HFPERCLKEN0 |= CMU_HFPERCLKEN0_GPIO | CMU_HFPERCLKEN0_UART0;

    /* LOCATION 1: TX=PE0 (push-pull output), RX=PE1 (input). */
    GPIO_Px_MODEL(GPIO_PORTE) =
        (GPIO_Px_MODEL(GPIO_PORTE) & ~0xFFu)
        | (GPIO_MODE_PUSHPULL << 0) | (GPIO_MODE_INPUT << 4);
    GPIO_Px_DOUTSET(GPIO_PORTE) = (1u << 0);   /* idle-high TX line */

    /* Reset/clear, async 8N1, default 16x oversampling. */
    UART0_CMD   = UART_CMD_CLEARTX | UART_CMD_CLEARRX
                | UART_CMD_RXDIS | UART_CMD_TXDIS;
    UART0_CTRL  = UART_CTRL_OVS_X16;
    UART0_FRAME = UART_FRAME_8N1;

    /* Fractional baud divider (rounded). */
    UART0_CLKDIV = ((256u * BL_UART_PCLK) / (16u * baud)) - 256u;

    /* Route TX/RX pins to the selected location and enable the UART. */
    UART0_ROUTE = UART_ROUTE_TXPEN | UART_ROUTE_RXPEN
                | UART_ROUTE_LOCATION(BL_UART_LOC);
    UART0_CMD   = UART_CMD_RXEN | UART_CMD_TXEN;
    return BL_OK;
}

static bool u_data_ready(void) { return (UART0_STATUS & UART_STATUS_RXDATAV) != 0; }

static int u_getc(void)
{
    if (!(UART0_STATUS & UART_STATUS_RXDATAV)) return -1;
    return (int)(UART0_RXDATA & 0xFFu);
}

static bl_status_t u_putc(uint8_t c)
{
    while (!(UART0_STATUS & UART_STATUS_TXBL)) { }
    UART0_TXDATA = c;
    return BL_OK;
}

static void u_flush(void) { while (!(UART0_STATUS & UART_STATUS_TXC)) { } }

const transport_drv_t efm32gg_usart = {
    .name = "usart", .init = u_init, .getc = u_getc, .putc = u_putc,
    .data_ready = u_data_ready, .flush = u_flush, .probe = 0,
};

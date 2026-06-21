/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_uart_nrf52840.c
 * \brief nRF52840 legacy UART0 (NRF_UART0), polled. Pins are routed by PSEL.TXD/RXD
 *        (any GPIO via the flexible pin mux); BAUDRATE uses Nordic's encoded value
 *        (115200 = 0x01D7E000), not a divisor. STARTTX/STARTRX kick the transmitter
 *        and receiver; TXDRDY/RXDRDY events signal byte completion. The UARTE/DMA
 *        variant is deliberately avoided to keep the bootloader simple.
 */
#include "mcu.h"
#include "config.h"
#include "driver_uart_nrf52840.h"

static uint32_t baud_to_reg(uint32_t bitrate)
{
    switch (bitrate) {
    case 9600u:   return UART0_BAUD_9600;
    case 38400u:  return UART0_BAUD_38400;
    case 115200u: return UART0_BAUD_115200;
    default:      return UART0_BAUD_115200;
    }
}

static bl_status_t u_init(const transport_cfg_t *cfg)
{
    uint32_t bitrate = cfg->bitrate ? cfg->bitrate : BL_UART_BAUD;

    UART0_ENABLE = UART0_ENABLE_DISABLED;

    /* Route TX/RX to the configured GPIO pins (PSEL.* hold the pin number; the
     * CONNECT bit is bit 31, cleared to connect). RTS/CTS stay disconnected. */
    UART0_PSEL_TXD = BL_UART_TXD_PIN;
    UART0_PSEL_RXD = BL_UART_RXD_PIN;
    UART0_PSEL_RTS = UART0_PSEL_DISCONNECT;
    UART0_PSEL_CTS = UART0_PSEL_DISCONNECT;

    UART0_CONFIG   = 0u;                       /* 8N1, no parity, no flow ctl  */
    UART0_BAUDRATE = baud_to_reg(bitrate);
    UART0_ENABLE   = UART0_ENABLE_ENABLED;

    UART0_EVENT_RXDRDY = 0u;
    UART0_EVENT_TXDRDY = 0u;
    UART0_TASK_STARTRX = 1u;
    UART0_TASK_STARTTX = 1u;
    return BL_OK;
}

static bool u_data_ready(void) { return UART0_EVENT_RXDRDY != 0u; }

static int u_getc(void)
{
    if (UART0_EVENT_RXDRDY == 0u) return -1;
    UART0_EVENT_RXDRDY = 0u;
    return (int)(UART0_RXD & 0xFFu);
}

static bl_status_t u_putc(uint8_t c)
{
    UART0_EVENT_TXDRDY = 0u;
    UART0_TXD = c;
    while (UART0_EVENT_TXDRDY == 0u) { }
    UART0_EVENT_TXDRDY = 0u;
    return BL_OK;
}

static void u_flush(void) { /* u_putc blocks until TXDRDY; nothing buffered. */ }

const transport_drv_t nrf52840_uart = {
    .name = "uart", .init = u_init, .getc = u_getc, .putc = u_putc,
    .data_ready = u_data_ready, .flush = u_flush, .probe = 0,
};

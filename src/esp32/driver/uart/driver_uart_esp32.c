/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/**
 * \file driver_uart_esp32.c
 * \brief ESP32 (original) UART0 (the ROM/console UART; GPIO3 RX / GPIO1 TX on most
 *        ESP32 DevKits), polled. The ROM bootloader already configured the UART0
 *        pins and clock; we (re)program the baud divider and read/write the FIFO
 *        directly.
 *
 *        DIFFERENCE vs the S3/C3 UART driver: the ORIGINAL ESP32 FIFO counters in
 *        UART_STATUS_REG are 8-bit (RXFIFO_CNT [7:0], TXFIFO_CNT [23:16]) and there
 *        is no UART_CLK_CONF_REG — the clock is APB divided by UART_CLKDIV only.
 *        UNVERIFIED on hardware; toolchain-verified (xtensa-esp32-elf-gcc 15.2.0).
 */
#include "mcu.h"
#include "config.h"
#include "driver_uart_esp32.h"

static inline uint32_t rxfifo_cnt(void)
{
    return (UART0_STATUS_REG >> UART_RXFIFO_CNT_S) & UART_RXFIFO_CNT_M;
}
static inline uint32_t txfifo_cnt(void)
{
    return (UART0_STATUS_REG >> UART_TXFIFO_CNT_S) & UART_TXFIFO_CNT_M;
}

static bl_status_t u_init(const transport_cfg_t *cfg)
{
    DPORT_PERIP_CLK_EN_REG |= DPORT_UART_CLK_EN;

    uint32_t baud = cfg->bitrate ? cfg->bitrate : BL_UART_BAUD;
    /* CLKDIV = source_clock / baud. ESP32 UART0 source is APB after reset
     * (BL_UART_PCLK); the fractional part is left at 0 (whole divider). The
     * integer divider occupies the low 20 bits. */
    UART0_CLKDIV_REG = (BL_UART_PCLK / baud) & 0x000FFFFFu;
    return BL_OK;
}

static bool u_data_ready(void) { return rxfifo_cnt() != 0u; }

static int u_getc(void)
{
    if (rxfifo_cnt() == 0u) return -1;
    return (int)(UART0_FIFO_REG & 0xFFu);
}

static bl_status_t u_putc(uint8_t c)
{
    while (txfifo_cnt() >= UART_TXFIFO_DEPTH) { }
    UART0_FIFO_REG = c;
    return BL_OK;
}

static void u_flush(void) { while (txfifo_cnt() != 0u) { } }

const transport_drv_t esp32_uart = {
    .name = "uart", .init = u_init, .getc = u_getc, .putc = u_putc,
    .data_ready = u_data_ready, .flush = u_flush, .probe = 0,
};

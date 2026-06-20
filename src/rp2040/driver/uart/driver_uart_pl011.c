/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_uart_pl011.c
 * \brief RP2040 UART0 on the ARM PrimeCell PL011 (GPIO0 TX / GPIO1 RX, FUNCSEL 2),
 *        polled. Baud divisor uses a 48 MHz UART reference clock (clk_peri at reset
 *        after the bootrom brings the ring oscillator up; see note below).
 *
 * NOTE on the clock: the bootrom runs the system from a ~6.5 MHz ring oscillator
 * (ROSC) and does NOT start the crystal/PLL. A robust bootloader would configure
 * clk_peri from a known source; here we keep it minimal and assume the configured
 * BL_UART_PCLK (config.h) matches clk_peri. The baud math is the standard PL011
 * 16x-oversampled fractional divisor. On real silicon, validate the actual
 * clk_peri after hal_clock_init() (HW validation is a separate TODO).
 */
#include "mcu.h"
#include "config.h"
#include "driver_uart_pl011.h"

static void uart_pads_funcsel(void)
{
    /* Bring IO_BANK0, PADS_BANK0 and UART0 out of reset. */
    RESETS_RESET &= ~(RESETS_IO_BANK0 | RESETS_PADS_BANK0 | RESETS_UART0);
    while ((RESETS_RESET_DONE & (RESETS_IO_BANK0 | RESETS_PADS_BANK0 | RESETS_UART0))
           != (RESETS_IO_BANK0 | RESETS_PADS_BANK0 | RESETS_UART0)) { }

    /* GPIO0 = UART0 TX, GPIO1 = UART0 RX (FUNCSEL 2). */
    PADS_BANK0_GPIO(BL_UART_TX_PIN) &= ~PADS_OD;
    PADS_BANK0_GPIO(BL_UART_RX_PIN) |=  PADS_IE;
    IO_BANK0_GPIO_CTRL(BL_UART_TX_PIN) = IO_FUNC_UART;
    IO_BANK0_GPIO_CTRL(BL_UART_RX_PIN) = IO_FUNC_UART;
}

static bl_status_t u_init(const transport_cfg_t *cfg)
{
    uint32_t baud = (cfg && cfg->bitrate) ? cfg->bitrate : BL_UART_BAUD;

    uart_pads_funcsel();

    UART0_CR = 0u;                      /* disable while configuring */

    /* PL011 fractional baud divisor: BAUDDIV = clk / (16 * baud).
     * IBRD = integer part; FBRD = round(frac * 64). */
    uint32_t div64 = (8u * BL_UART_PCLK / baud);     /* = 64 * clk/(16*baud) */
    uint32_t ibrd  = div64 >> 6;
    uint32_t fbrd  = ((div64 & 0x3fu) + 1u) >> 1;
    if (ibrd == 0u) { ibrd = 1u; fbrd = 0u; }
    UART0_IBRD = ibrd;
    UART0_FBRD = fbrd;

    UART0_LCR_H = UART_LCR_H_WLEN_8 | UART_LCR_H_FEN;          /* 8N1, FIFOs on */
    UART0_CR    = UART_CR_UARTEN | UART_CR_TXE | UART_CR_RXE;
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

const transport_drv_t rp2040_uart_pl011 = {
    .name = "uart", .init = u_init, .getc = u_getc, .putc = u_putc,
    .data_ready = u_data_ready, .flush = u_flush, .probe = 0,
};

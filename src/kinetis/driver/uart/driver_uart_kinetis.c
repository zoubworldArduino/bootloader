/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_uart_kinetis.c
 * \brief NXP Kinetis UART0 USART transport. UART0 is clocked from the system clock;
 *        out of reset the MCG is in FEI mode (~20.97 MHz core), used as the baud
 *        reference. Baud = clock / (16 * (SBR + BRFA/32)).
 */
#include "mcu.h"
#include "config.h"
#include "driver_uart_kinetis.h"

#ifndef KINETIS_UART_CLK_HZ
#define KINETIS_UART_CLK_HZ   20971520u   /* FEI MCGOUTCLK reset default */
#endif

static bl_status_t uart_init(const transport_cfg_t *cfg)
{
    uint32_t baud = cfg->bitrate ? cfg->bitrate : 115200u;

    /* Clock gates: UART0 + PORTB (PTB16/PTB17 alt-mux). */
    SIM->SCGC4 |= SIM_SCGC4_UART0_MASK;
    SIM->SCGC5 |= SIM_SCGC5_PORTB_MASK;

    /* PTB16 = UART0_RX, PTB17 = UART0_TX, both ALT3. */
    PORTB->PCR[16] = PORT_PCR_MUX(3);
    PORTB->PCR[17] = PORT_PCR_MUX(3);

    UART0->C2 = 0;                                  /* disable TX/RX while configuring */

    uint32_t sbr  = KINETIS_UART_CLK_HZ / (16u * baud);
    uint32_t brfa = ((2u * KINETIS_UART_CLK_HZ) / baud) - (sbr * 32u);

    UART0->BDH = (uint8_t)((sbr >> 8) & UART_BDH_SBR_MASK);
    UART0->BDL = (uint8_t)(sbr & 0xFFu);
    UART0->C4  = (uint8_t)((UART0->C4 & ~UART_C4_BRFA_MASK) | (brfa & UART_C4_BRFA_MASK));

    UART0->C1 = 0;                                  /* 8N1 */
    UART0->C2 = UART_C2_TE_MASK | UART_C2_RE_MASK;
    return BL_OK;
}

static bool uart_data_ready(void) { return (UART0->S1 & UART_S1_RDRF_MASK) != 0; }
static int  uart_getc(void)
{
    if (!(UART0->S1 & UART_S1_RDRF_MASK)) return -1;
    return (int)UART0->D;
}
static bl_status_t uart_putc(uint8_t c)
{
    while (!(UART0->S1 & UART_S1_TDRE_MASK)) { }
    UART0->D = c;
    return BL_OK;
}
static void uart_flush(void) { while (!(UART0->S1 & UART_S1_TC_MASK)) { } }

const transport_drv_t kinetis_uart0 = {
    .name = "usart", .init = uart_init, .getc = uart_getc, .putc = uart_putc,
    .data_ready = uart_data_ready, .flush = uart_flush, .probe = 0,
};

/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file driver_usart_ch32.c \brief CH32V307 USART1 (PA9 TX / PA10 RX), polled.
 *  WCH STM32F1-style USART: STATR/DATAR/BRR/CTLR1 mapped on SR/DR/BRR/CR1. */
#include "mcu.h"
#include "config.h"
#include "driver_usart_ch32.h"

static bl_status_t u_init(const transport_cfg_t *cfg)
{
    RCC_APB2PCENR |= RCC_APB2PCENR_IOPAEN | RCC_APB2PCENR_USART1EN;
    /* PA9 = AF push-pull 50 MHz (0xB), PA10 = input floating (0x4) in CFGHR. */
    GPIOA_CFGHR = (GPIOA_CFGHR & ~0x00000FF0u) | (0xBu << 4) | (0x4u << 8);

    uint32_t baud = cfg->bitrate ? cfg->bitrate : BL_UART_BAUD;
    USART1_BRR = BL_UART_PCLK / baud;                 /* 16x oversampling */
    USART1_CTLR1 = USART_CTLR1_UE | USART_CTLR1_RE | USART_CTLR1_TE;
    return BL_OK;
}

static bool u_data_ready(void) { return (USART1_STATR & USART_STATR_RXNE) != 0; }
static int  u_getc(void)
{
    if (!(USART1_STATR & USART_STATR_RXNE)) return -1;
    return (int)(USART1_DATAR & 0xFF);
}
static bl_status_t u_putc(uint8_t c)
{
    while (!(USART1_STATR & USART_STATR_TXE)) { }
    USART1_DATAR = c;
    return BL_OK;
}
static void u_flush(void) { while (!(USART1_STATR & USART_STATR_TC)) { } }

const transport_drv_t ch32_usart = {
    .name = "usart", .init = u_init, .getc = u_getc, .putc = u_putc,
    .data_ready = u_data_ready, .flush = u_flush, .probe = 0,
};

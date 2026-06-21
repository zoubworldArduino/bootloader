/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_usart_stm32f1.c
 * \brief STM32F1 USART1 (PA9 TX / PA10 RX), polled. PCLK2 @ 8 MHz (HSI reset).
 *        F1 GPIO uses CRL/CRH config nibbles (no AFR): PA9 = AF push-pull output
 *        50 MHz (0xB), PA10 = floating input (0x4). Baud = PCLK2 / bitrate.
 */
#include "mcu.h"
#include "config.h"
#include "driver_usart_stm32f1.h"

static bl_status_t u_init(const transport_cfg_t *cfg)
{
    RCC_APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_AFIOEN | RCC_APB2ENR_USART1EN;

    /* PA9 (TX): MODE=0b11 (output 50 MHz), CNF=0b10 (alt-func push-pull) -> 0xB.
     * PA10 (RX): MODE=0b00 (input), CNF=0b01 (floating input)           -> 0x4. */
    GPIOA_CRH &= ~((0xFu << ((9u - 8u) * 4u)) | (0xFu << ((10u - 8u) * 4u)));
    GPIOA_CRH |=  ((0xBu << ((9u - 8u) * 4u)) | (0x4u << ((10u - 8u) * 4u)));

    uint32_t baud = cfg->bitrate ? cfg->bitrate : BL_UART_BAUD;
    USART1_BRR = BL_UART_PCLK / baud;                  /* 16x oversampling */
    USART1_CR1 = USART_CR1_RE | USART_CR1_TE | USART_CR1_UE;
    return BL_OK;
}

static bool u_data_ready(void) { return (USART1_SR & USART_SR_RXNE) != 0; }
static int  u_getc(void)
{
    if (!(USART1_SR & USART_SR_RXNE)) return -1;
    return (int)(USART1_DR & 0xFF);
}
static bl_status_t u_putc(uint8_t c)
{
    while (!(USART1_SR & USART_SR_TXE)) { }
    USART1_DR = c;
    return BL_OK;
}
static void u_flush(void) { while (!(USART1_SR & USART_SR_TC)) { } }

const transport_drv_t stm32f1_usart = {
    .name = "usart", .init = u_init, .getc = u_getc, .putc = u_putc,
    .data_ready = u_data_ready, .flush = u_flush, .probe = 0,
};

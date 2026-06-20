/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_usart_stm32f4.c
 * \brief STM32F4 USART2 (PA2 TX / PA3 RX, AF7), polled. APB1 @ 16 MHz (HSI reset).
 */
#include "mcu.h"
#include "config.h"
#include "driver_usart_stm32f4.h"

static bl_status_t u_init(const transport_cfg_t *cfg)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    RCC->APB1ENR |= RCC_APB1ENR_USART2EN;

    /* PA2, PA3 → alternate function 7 (USART2). */
    GPIOA->MODER &= ~((3u << (2 * 2)) | (3u << (2 * 3)));
    GPIOA->MODER |=  ((2u << (2 * 2)) | (2u << (2 * 3)));        /* AF mode */
    GPIOA->AFR[0] &= ~((0xFu << (4 * 2)) | (0xFu << (4 * 3)));
    GPIOA->AFR[0] |=  ((7u << (4 * 2)) | (7u << (4 * 3)));       /* AF7 */

    uint32_t baud = cfg->bitrate ? cfg->bitrate : BL_UART_BAUD;
    USART2->BRR = BL_UART_PCLK / baud;                          /* 16x oversampling */
    USART2->CR1 = USART_CR1_RE | USART_CR1_TE | USART_CR1_UE;
    return BL_OK;
}

static bool u_data_ready(void) { return (USART2->SR & USART_SR_RXNE) != 0; }
static int  u_getc(void)
{
    if (!(USART2->SR & USART_SR_RXNE)) return -1;
    return (int)(USART2->DR & 0xFF);
}
static bl_status_t u_putc(uint8_t c)
{
    while (!(USART2->SR & USART_SR_TXE)) { }
    USART2->DR = c;
    return BL_OK;
}
static void u_flush(void) { while (!(USART2->SR & USART_SR_TC)) { } }

const transport_drv_t stm32f4_usart = {
    .name = "usart", .init = u_init, .getc = u_getc, .putc = u_putc,
    .data_ready = u_data_ready, .flush = u_flush, .probe = 0,
};

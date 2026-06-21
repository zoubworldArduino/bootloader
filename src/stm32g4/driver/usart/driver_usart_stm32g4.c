/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_usart_stm32g4.c
 * \brief STM32G4 USART2 (PA2 TX / PA3 RX, AF7), polled. PCLK1 @ 16 MHz (HSI16
 *        reset clock). The G4 USART is the recent F0/G0-style IP: status flags
 *        live in ISR (not SR), data in RDR/TDR (not DR). GPIOA uses MODER (AF
 *        mode 0b10) + AFRL nibbles (AF7), like the F4 sibling. Baud = PCLK1/baud
 *        (16x oversampling).
 */
#include "mcu.h"
#include "config.h"
#include "driver_usart_stm32g4.h"

static bl_status_t u_init(const transport_cfg_t *cfg)
{
    RCC_AHB2ENR  |= RCC_AHB2ENR_GPIOAEN;
    RCC_APB1ENR1 |= RCC_APB1ENR1_USART2EN;

    /* PA2, PA3 -> alternate function 7 (USART2). */
    GPIOA_MODER &= ~((3u << (2 * 2)) | (3u << (2 * 3)));
    GPIOA_MODER |=  ((2u << (2 * 2)) | (2u << (2 * 3)));        /* AF mode */
    GPIOA_AFRL  &= ~((0xFu << (4 * 2)) | (0xFu << (4 * 3)));
    GPIOA_AFRL  |=  ((7u << (4 * 2)) | (7u << (4 * 3)));        /* AF7 */

    uint32_t baud = cfg->bitrate ? cfg->bitrate : BL_UART_BAUD;
    USART2_BRR = BL_UART_PCLK / baud;                          /* 16x oversampling */
    USART2_CR1 = USART_CR1_RE | USART_CR1_TE | USART_CR1_UE;
    return BL_OK;
}

static bool u_data_ready(void) { return (USART2_ISR & USART_ISR_RXNE) != 0; }
static int  u_getc(void)
{
    if (!(USART2_ISR & USART_ISR_RXNE)) return -1;
    return (int)(USART2_RDR & 0xFF);
}
static bl_status_t u_putc(uint8_t c)
{
    while (!(USART2_ISR & USART_ISR_TXE)) { }
    USART2_TDR = c;
    return BL_OK;
}
static void u_flush(void) { while (!(USART2_ISR & USART_ISR_TC)) { } }

const transport_drv_t stm32g4_usart = {
    .name = "usart", .init = u_init, .getc = u_getc, .putc = u_putc,
    .data_ready = u_data_ready, .flush = u_flush, .probe = 0,
};

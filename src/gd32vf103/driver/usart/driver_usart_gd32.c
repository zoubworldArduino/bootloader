/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file driver_usart_gd32.c \brief GD32VF103 USART0 (PA9 TX/PA10 RX), polled. */
#include "mcu.h"
#include "config.h"
#include "driver_usart_gd32.h"
static bl_status_t u_init(const transport_cfg_t *cfg) {
    RCU_APB2EN |= RCU_APB2EN_PAEN | RCU_APB2EN_USART0EN;
    /* PA9 = AF push-pull 50MHz (0xB), PA10 = input floating (0x4) in CTL1. */
    GPIOA_CTL1 = (GPIOA_CTL1 & ~0x00000FF0u) | (0xBu << 4) | (0x4u << 8);
    uint32_t baud = cfg->bitrate ? cfg->bitrate : BL_UART_BAUD;
    USART0_BAUD = BL_UART_PCLK / baud;
    USART0_CTL0 = USART_CTL0_UEN | USART_CTL0_REN | USART_CTL0_TEN;
    return BL_OK;
}
static bool u_dr(void){ return (USART0_STAT & USART_STAT_RBNE) != 0; }
static int  u_getc(void){ if(!(USART0_STAT & USART_STAT_RBNE)) return -1; return (int)(USART0_DATA & 0xFF); }
static bl_status_t u_putc(uint8_t c){ while(!(USART0_STAT & USART_STAT_TBE)){} USART0_DATA = c; return BL_OK; }
static void u_flush(void){ while(!(USART0_STAT & USART_STAT_TC)){} }
const transport_drv_t gd32_usart = { .name="usart", .init=u_init, .getc=u_getc,
    .putc=u_putc, .data_ready=u_dr, .flush=u_flush, .probe=0 };

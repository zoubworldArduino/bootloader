/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_usart_uc3.c
 * \brief AT32UC3 USART0 transport (AVR32), polled. UNVERIFIED (see src/at32uc3/README).
 *        GPIO peripheral-mux for the USART pins is a TODO (needs ASF pin tables).
 */
#include "uc3_regs.h"
#include "config.h"
#include "driver_usart_uc3.h"

static bl_status_t u_init(const transport_cfg_t *cfg)
{
    uint32_t baud = cfg->bitrate ? cfg->bitrate : BL_UART_BAUD;
    UC3_US_CR   = (1u << 2) | (1u << 3);          /* RSTRX | RSTTX */
    UC3_US_MR   = UC3_US_MR_8N1;
    UC3_US_BRGR = BL_UART_MCK / (16u * baud);     /* CD = MCK / (16*baud) */
    UC3_US_CR   = UC3_US_CR_RXEN | UC3_US_CR_TXEN;
    return BL_OK;
}

static bool u_data_ready(void) { return (UC3_US_CSR & UC3_US_CSR_RXRDY) != 0; }
static int  u_getc(void)
{
    if (!(UC3_US_CSR & UC3_US_CSR_RXRDY)) return -1;
    return (int)(UC3_US_RHR & 0xFF);
}
static bl_status_t u_putc(uint8_t c)
{
    while (!(UC3_US_CSR & UC3_US_CSR_TXRDY)) { }
    UC3_US_THR = c;
    return BL_OK;
}
static void u_flush(void) { while (!(UC3_US_CSR & UC3_US_CSR_TXEMPTY)) { } }

const transport_drv_t uc3_usart = {
    .name = "usart", .init = u_init, .getc = u_getc, .putc = u_putc,
    .data_ready = u_data_ready, .flush = u_flush, .probe = 0,
};

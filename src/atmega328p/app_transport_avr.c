/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file app_transport_avr.c
 * \brief ATmega transport binding (USART0). Port-layer counterpart of the SAMD one.
 */
#include "app_transport.h"
#include "transport.h"
#include "config.h"
#include "driver_usart_avr.h"

void bl_setup_transport(void)
{
    transport_cfg_t cfg = { 0 };
    cfg.bitrate = BL_UART_BAUD;
    transport_select(&avr_usart, &cfg);
}

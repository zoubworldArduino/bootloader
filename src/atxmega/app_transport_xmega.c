/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file app_transport_xmega.c
 * \brief ATxmega transport binding (USARTC0). Port-layer counterpart of the ATmega
 *        and SAMD ones — selects the polled XMEGA USART for the protocol layer.
 */
#include "app_transport.h"
#include "transport.h"
#include "config.h"
#include "driver_usart_xmega.h"

void bl_setup_transport(void)
{
    transport_cfg_t cfg = { 0 };
    cfg.bitrate = BL_UART_BAUD;
    transport_select(&xmega_usart, &cfg);
}

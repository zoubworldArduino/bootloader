/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file app_transport_ch32.c \brief CH32V307 transport binding (USART1). */
#include "app_transport.h"
#include "transport.h"
#include "config.h"
#include "driver_usart_ch32.h"
void bl_setup_transport(void)
{
    transport_cfg_t cfg = {0};
    cfg.bitrate = BL_UART_BAUD;
    transport_select(&ch32_usart, &cfg);
}

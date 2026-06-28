/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file app_transport_pic32mk.c \brief PIC32MK1024MCF064 transport binding (UART1). */
#include "app_transport.h"
#include "transport.h"
#include "config.h"
#include "driver_uart_pic32mk.h"
void bl_setup_transport(void)
{
    transport_cfg_t cfg = { 0 };
    cfg.bitrate = BL_UART_BAUD;
    transport_select(&pic32_uart, &cfg);
}

/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file app_transport_pic32mm.c \brief PIC32MM2048EFH100 transport binding (UART1). */
#include "app_transport.h"
#include "transport.h"
#include "config.h"
#include "driver_uart_pic32mm.h"
void bl_setup_transport(void)
{
    transport_cfg_t cfg = { 0 };
    cfg.bitrate = BL_UART_BAUD;
    transport_select(&pic32_uart, &cfg);
}

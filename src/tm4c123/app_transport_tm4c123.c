/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file app_transport_tm4c123.c \brief TM4C123 transport binding (UART0, PA0/PA1). */
#include "app_transport.h"
#include "transport.h"
#include "config.h"
#include "driver_uart_tm4c123.h"
void bl_setup_transport(void)
{
    transport_cfg_t cfg = { 0 };
    cfg.bitrate = BL_UART_BAUD;
    transport_select(&tm4c123_uart, &cfg);
}

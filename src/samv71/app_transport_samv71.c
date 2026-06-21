/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file app_transport_samv71.c
 * \brief SAMV71 transport binding (UART0). Port-layer counterpart of the SAM3X one.
 */
#include "app_transport.h"
#include "transport.h"
#include "config.h"
#include "driver_uart_samv71.h"

void bl_setup_transport(void)
{
    transport_cfg_t cfg = { 0 };
    cfg.bitrate = BL_UART_BAUD;
    transport_select(&samv71_uart, &cfg);
}

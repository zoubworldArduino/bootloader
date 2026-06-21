/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file app_transport_ra4m1.c \brief RA4M1 transport binding (SCI2 UART, P301/P302). */
#include "app_transport.h"
#include "transport.h"
#include "config.h"
#include "driver_uart_ra4m1.h"
void bl_setup_transport(void)
{
    transport_cfg_t cfg = { 0 };
    cfg.bitrate = BL_UART_BAUD;
    transport_select(&ra4m1_uart, &cfg);
}

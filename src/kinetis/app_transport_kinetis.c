/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/** \file app_transport_kinetis.c \brief Kinetis transport binding (UART0). */
#include "app_transport.h"
#include "transport.h"
#include "config.h"
#include "driver_uart_kinetis.h"

void bl_setup_transport(void)
{
    transport_cfg_t cfg = { 0 };
    cfg.bitrate = BL_UART_BAUD;
    transport_select(&kinetis_uart0, &cfg);
}

/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file app_transport_rp2040.c \brief RP2040 transport binding (UART0 PL011). */
#include "app_transport.h"
#include "transport.h"
#include "config.h"
#include "driver_uart_pl011.h"
void bl_setup_transport(void)
{
    transport_cfg_t cfg = { 0 };
    cfg.bitrate = BL_UART_BAUD;
    transport_select(&rp2040_uart_pl011, &cfg);
}

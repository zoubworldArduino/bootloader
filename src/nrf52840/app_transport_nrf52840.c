/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file app_transport_nrf52840.c \brief nRF52840 transport binding (legacy UART0). */
#include "app_transport.h"
#include "transport.h"
#include "config.h"
#include "driver_uart_nrf52840.h"
void bl_setup_transport(void)
{
    transport_cfg_t cfg = { 0 };
    cfg.bitrate = BL_UART_BAUD;
    transport_select(&nrf52840_uart, &cfg);
}

/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file app_transport_esp32c3.c \brief ESP32-C3 transport binding (UART0). */
#include "app_transport.h"
#include "transport.h"
#include "config.h"
#include "driver_uart_esp32c3.h"
void bl_setup_transport(void)
{
    transport_cfg_t cfg = { 0 };
    cfg.bitrate = BL_UART_BAUD;
    transport_select(&esp32c3_uart, &cfg);
}

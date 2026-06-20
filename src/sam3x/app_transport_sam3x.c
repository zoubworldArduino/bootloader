/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file app_transport_sam3x.c
 * \brief SAM3X transport binding (UART). Port-layer counterpart of the SAMD/AVR ones.
 */
#include "app_transport.h"
#include "transport.h"
#include "config.h"
#include "driver_uart_sam3x.h"

void bl_setup_transport(void)
{
    transport_cfg_t cfg = { 0 };
    cfg.bitrate = BL_UART_BAUD;
    transport_select(&sam3x_uart, &cfg);
}

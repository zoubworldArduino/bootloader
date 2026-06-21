/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file app_transport_pic18.c \brief PIC18F46K50 transport binding (EUSART1). */
#include "app_transport.h"
#include "transport.h"
#include "config.h"
#include "driver_eusart_pic18.h"

void bl_setup_transport(void)
{
    transport_cfg_t cfg = { 0 };
    cfg.bitrate = BL_UART_BAUD;
    transport_select(&pic18_eusart, &cfg);
}

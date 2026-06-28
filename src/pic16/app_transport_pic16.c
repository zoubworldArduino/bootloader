/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file app_transport_pic16.c \brief PIC16F1 transport binding (EUSART1). */
#include "app_transport.h"
#include "transport.h"
#include "config.h"
#include "driver_eusart_pic16.h"

void bl_setup_transport(void)
{
    transport_cfg_t cfg = { 0 };
    cfg.bitrate = BL_UART_BAUD;
    transport_select(&pic16_eusart, &cfg);
}

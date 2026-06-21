/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file app_transport_uc3.c \brief AT32UC3 transport binding (USART). */
#include <string.h>
#include "app_transport.h"
#include "transport.h"
#include "config.h"
#include "driver_usart_uc3.h"
void bl_setup_transport(void)
{
    transport_cfg_t cfg;
    memset(&cfg, 0, sizeof cfg);   /* zero-init (avr32-gcc 4.4.7 -Wextra rejects = {0}) */
    cfg.bitrate = BL_UART_BAUD;
    transport_select(&uc3_usart, &cfg);
}

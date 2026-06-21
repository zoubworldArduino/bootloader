/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file app_transport_efm32gg.c \brief EFM32GG transport binding (UART0). */
#include "app_transport.h"
#include "transport.h"
#include "config.h"
#include "driver_usart_efm32gg.h"
void bl_setup_transport(void)
{
    transport_cfg_t cfg = { 0 };
    cfg.bitrate = BL_UART_BAUD;
    transport_select(&efm32gg_usart, &cfg);
}

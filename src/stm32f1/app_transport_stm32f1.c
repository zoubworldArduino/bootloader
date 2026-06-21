/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file app_transport_stm32f1.c \brief STM32F1 transport binding (USART1). */
#include "app_transport.h"
#include "transport.h"
#include "config.h"
#include "driver_usart_stm32f1.h"
void bl_setup_transport(void)
{
    transport_cfg_t cfg = { 0 };
    cfg.bitrate = BL_UART_BAUD;
    transport_select(&stm32f1_usart, &cfg);
}

/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file app_transport_stm32g4.c \brief STM32G4 transport binding (USART2). */
#include "app_transport.h"
#include "transport.h"
#include "config.h"
#include "driver_usart_stm32g4.h"
void bl_setup_transport(void)
{
    transport_cfg_t cfg = { 0 };
    cfg.bitrate = BL_UART_BAUD;
    transport_select(&stm32g4_usart, &cfg);
}

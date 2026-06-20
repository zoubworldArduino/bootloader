/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file app_transport_gd32.c \brief GD32VF103 transport binding (USART0). */
#include "app_transport.h"
#include "transport.h"
#include "config.h"
#include "driver_usart_gd32.h"
void bl_setup_transport(void){ transport_cfg_t cfg={0}; cfg.bitrate=BL_UART_BAUD; transport_select(&gd32_usart,&cfg); }

/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file app_transport_at90can.c
 * \brief AT90CAN transport binding. Selects the native Atmel CAN module when
 *        built with TRANSPORT=can (-DBL_TRANSPORT_CAN), else USART0 (default).
 *
 * This is the AT90CAN counterpart of src/atmega328p/app_transport_avr.c; the
 * classic-AVR group keeps using that shared (USART-only) file, while AT90CAN
 * builds that opt into CAN swap in this one (see config/targets/at90can128.mk).
 */
#include "app_transport.h"
#include "transport.h"
#include "config.h"
#include "driver_usart_avr.h"
#if defined(BL_TRANSPORT_CAN)
#include "driver_can_at90can.h"
#endif

void bl_setup_transport(void)
{
#if defined(BL_TRANSPORT_CAN)
    /* Native Atmel AVR CAN module. Bytes are framed into classic CAN 2.0 frames
     * per the convention in driver_can_at90can.h. */
    transport_cfg_t cfg = { 0 };
    cfg.instance = BL_CAN_INSTANCE;
    cfg.bitrate  = BL_CAN_BITRATE;
    cfg.address  = BL_CAN_TX_ID;
    transport_select(&at90can_can, &cfg);
#else
    /* USART0 (default). */
    transport_cfg_t cfg = { 0 };
    cfg.bitrate = BL_UART_BAUD;
    transport_select(&avr_usart, &cfg);
#endif
}

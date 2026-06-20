/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_usart_avr.h
 * \brief ATmega USART0 transport (8-bit AVR). Same transport_drv_t contract as the
 *        SAMD SERCOM USART — the personalities and protocol run unchanged.
 */
#ifndef DRIVER_USART_AVR_H
#define DRIVER_USART_AVR_H

#include "bl_types.h"
#include "transport.h"

extern const transport_drv_t avr_usart;

#endif /* DRIVER_USART_AVR_H */

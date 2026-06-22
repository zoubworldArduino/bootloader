/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_usart_xmega.h
 * \brief ATxmega USARTC0 transport (8-bit AVR XMEGA). Same transport_drv_t contract
 *        as the ATmega USART0 and the SAMD SERCOM USART — the personalities and
 *        protocol run unchanged.
 */
#ifndef DRIVER_USART_XMEGA_H
#define DRIVER_USART_XMEGA_H

#include "bl_types.h"
#include "transport.h"

extern const transport_drv_t xmega_usart;

#endif /* DRIVER_USART_XMEGA_H */

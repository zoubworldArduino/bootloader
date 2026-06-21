/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_uart_samv71.h
 * \brief SAMV71 UART0 transport (dedicated UART peripheral, SAM-style, not SERCOM).
 *        Same transport_drv_t contract as the SAM3X UART — protocol runs unchanged.
 */
#ifndef DRIVER_UART_SAMV71_H
#define DRIVER_UART_SAMV71_H

#include "bl_types.h"
#include "transport.h"

extern const transport_drv_t samv71_uart;

#endif /* DRIVER_UART_SAMV71_H */

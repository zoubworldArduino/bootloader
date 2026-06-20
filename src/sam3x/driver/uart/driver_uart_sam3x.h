/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_uart_sam3x.h
 * \brief SAM3X8E UART transport (dedicated UART peripheral, not SERCOM). Same
 *        transport_drv_t contract — the personalities/protocol run unchanged.
 */
#ifndef DRIVER_UART_SAM3X_H
#define DRIVER_UART_SAM3X_H

#include "bl_types.h"
#include "transport.h"

extern const transport_drv_t sam3x_uart;

#endif /* DRIVER_UART_SAM3X_H */

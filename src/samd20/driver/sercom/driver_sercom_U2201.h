/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_sercom_U2201.h
 * \brief ATSAMD20 SERCOM-as-USART driver (IP SERCOM, Microchip module U2201).
 *
 * Driver layer (A): exposes a \ref transport_drv_t backed by a SERCOM running in
 * internal-clock asynchronous USART mode. Peripheral instance, pad selection
 * (RXPO/TXPO) and baud come from transport_cfg_t; GPIO pin-mux is done by the
 * caller (config/app). Shared by any CPU carrying SERCOM U2201 (e.g. SAMD20/D21).
 */
#ifndef DRIVER_SERCOM_U2201_H
#define DRIVER_SERCOM_U2201_H

#include "bl_types.h"
#include "transport.h"

/** SERCOM-as-USART transport driver instance. */
extern const transport_drv_t sercom_u2201_usart;
/** SERCOM-as-I2C-target transport driver instance (directive: 2nd transport). */
extern const transport_drv_t sercom_u2201_i2c;
/** SERCOM-as-SPI-target transport driver instance (3rd transport). */
extern const transport_drv_t sercom_u2201_spi;

#endif /* DRIVER_SERCOM_U2201_H */

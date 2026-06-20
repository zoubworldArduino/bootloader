/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_sercom_U2201.h
 * \brief SAMD21 SERCOM driver (IP SERCOM, Microchip module U2201).
 *
 * Driver layer (A): a SERCOM instance can be USART, SPI or I2C. This header
 * exposes the elementary per-mode primitives and the \ref transport_drv_t
 * instances the TAL binds to. Pin-mux and instance come from transport_cfg_t,
 * which lets the same code serve the autoprobe candidates (Q3), e.g. USART on
 * PA00/PA01 vs PB00/PB01. Shared by any CPU carrying SERCOM U2201.
 */
#ifndef DRIVER_SERCOM_U2201_H
#define DRIVER_SERCOM_U2201_H

#include "bl_types.h"
#include "transport.h"

/** SERCOM-as-USART transport driver (init/getc/putc/data_ready/flush/probe). */
extern const transport_drv_t sercom_u2201_usart;
/** SERCOM-as-SPI (target) transport driver. */
extern const transport_drv_t sercom_u2201_spi;
/** SERCOM-as-I2C (target) transport driver. */
extern const transport_drv_t sercom_u2201_i2c;

/* Low-level helpers (used by the transport drivers above). */
void        sercom_u2201_apply_pinmux(const transport_cfg_t *cfg);
bl_status_t sercom_u2201_usart_setup(uint8_t instance, uint32_t baud);

#endif /* DRIVER_SERCOM_U2201_H */

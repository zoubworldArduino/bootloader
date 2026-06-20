/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_sercom_U2201.h
 * \brief ATSAMD21 SERCOM-as-USART driver (SERCOM, nominal module U2201 but a
 *        DIFFERENT register revision than SAMD20: a dedicated SYNCBUSY register and
 *        a 2-bit TXPO/SAMPR). Same transport contract as the SAMD20 variant.
 */
#ifndef DRIVER_SERCOM_U2201_D21_H
#define DRIVER_SERCOM_U2201_D21_H

#include "bl_types.h"
#include "transport.h"

extern const transport_drv_t sercom_u2201_usart;

#endif /* DRIVER_SERCOM_U2201_D21_H */

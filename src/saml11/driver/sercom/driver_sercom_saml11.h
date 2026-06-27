/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_sercom_saml11.h
 * \brief ATSAML11 SERCOM USART transport driver, FLAT register style.
 *
 * Driver layer (A): polled asynchronous USART (internal clock, 16x oversampling)
 * used as the byte-stream transport. The SERCOM IP is the same generation as the
 * SAML21/SAMC21 SERCOM (same offsets and bit positions, verified in saml11_regs.h),
 * but its CMSIS device header is FLAT (plain uint registers, no .reg/.bit union),
 * so it has its own driver instead of reusing the SAMD U2201 union driver — exactly
 * like driver_port_saml11 and driver_nvmctrl_U2802. Exposes the standard
 * \ref transport_drv_t so the SAML11 app_transport binds it unchanged.
 */
#ifndef DRIVER_SERCOM_SAML11_H
#define DRIVER_SERCOM_SAML11_H

#include "transport.h"

/** Polled SERCOM0 USART transport (async, internal clock). */
extern const transport_drv_t sercom_saml11_usart;

#endif /* DRIVER_SERCOM_SAML11_H */

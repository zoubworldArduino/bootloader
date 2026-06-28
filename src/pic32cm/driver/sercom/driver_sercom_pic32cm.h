/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_sercom_pic32cm.h
 * \brief PIC32CM SERCOM USART transport driver, FLAT register style.
 *
 * Driver layer (A): polled asynchronous USART (internal clock, 16x oversampling)
 * used as the byte-stream transport. The SERCOM IP is the same generation as the
 * SAMC21/SAML21 SERCOM (same offsets and bit positions, modelled in
 * pic32cm_*_regs.h), but accessed flat (no .reg/.bit union) since the PIC32CM DFP
 * was unavailable. Exposes the standard \ref transport_drv_t so app_transport binds
 * it unchanged. Shared by the PIC32CM MC (M0+) and LS (M23) ports.
 */
#ifndef DRIVER_SERCOM_PIC32CM_H
#define DRIVER_SERCOM_PIC32CM_H

#include "transport.h"

/** Polled SERCOM0 USART transport (async, internal clock). */
extern const transport_drv_t sercom_pic32cm_usart;

#endif /* DRIVER_SERCOM_PIC32CM_H */

/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_sercom_pic32cx.h
 * \brief PIC32CX-SG SERCOM USART transport driver, FLAT register style.
 *
 * Driver layer (A): polled asynchronous USART (internal clock, 16x oversampling)
 * used as the byte-stream transport. The SERCOM IP is the same generation as the
 * SAME54 SERCOM (same offsets and bit positions, modelled in pic32cx_sg_regs.h),
 * accessed flat (no .reg/.bit union). Exposes the standard \ref transport_drv_t so
 * app_transport binds it unchanged.
 */
#ifndef DRIVER_SERCOM_PIC32CX_H
#define DRIVER_SERCOM_PIC32CX_H

#include "transport.h"

/** Polled SERCOM0 USART transport (async, internal clock). */
extern const transport_drv_t sercom_pic32cx_usart;

#endif /* DRIVER_SERCOM_PIC32CX_H */

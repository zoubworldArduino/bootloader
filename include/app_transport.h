/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file app_transport.h
 * \brief Config-driven transport binding shared by personalities. The per-target
 *        config + build (BL_TRANSPORT_*) pick which transport the app uses, so a
 *        personality is transport-agnostic (validates the TAL abstraction; basis
 *        for the gateway, directive #52).
 */
#ifndef APP_TRANSPORT_H
#define APP_TRANSPORT_H

/** Mux pins and bind the transport selected by config (USART default, or I2C). */
void bl_setup_transport(void);

#endif /* APP_TRANSPORT_H */

/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_clock_saml11.h
 * \brief ATSAML11 clock bring-up (OSC16M reset oscillator + GCLK PCHCTRL[] + MCLK),
 *        FLAT register style, kept minimal for the polled bootloader.
 *
 * At reset OSC16M drives GCLK generator 0 at 4 MHz straight to the Cortex-M23 core,
 * which is fast enough for the polled USART bootloader, so the core clock tree is
 * left at its reset state. The only active work is enabling a peripheral channel
 * (PCHCTRL) for the SERCOM core clock, mirroring the SAMC21 GCLK helper but via the
 * flat accessors in saml11_regs.h.
 */
#ifndef DRIVER_CLOCK_SAML11_H
#define DRIVER_CLOCK_SAML11_H

#include "bl_types.h"

#define SAML11_CORE_HZ   SAML11_GCLK0_HZ   /* 4 MHz OSC16M reset clock on GCLK0 */

/** Keep the OSC16M reset clock (4 MHz on GCLK0 → core); ensure it is ready. */
void clock_saml11_init(void);
/** Enable a GCLK peripheral channel (PCHCTRL) sourced from generator 0. */
void gclk_saml11_enable_channel(uint8_t periph_id);

#endif /* DRIVER_CLOCK_SAML11_H */

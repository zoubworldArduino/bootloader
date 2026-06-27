/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_clock_saml11.c
 * \brief ATSAML11 minimal clock bring-up, FLAT register style. Keeps the OSC16M
 *        reset clock (4 MHz on GCLK0 → Cortex-M23 core) and enables GCLK peripheral
 *        channels for the SERCOM core clock.
 */
#include "mcu.h"
#include "driver_clock_saml11.h"

void clock_saml11_init(void)
{
    /* OSC16M (reset default 4 MHz) already drives GCLK generator 0 → the core.
     * Just wait until the oscillator reports ready before using its clock. */
    while (!(OSCCTRL_STATUS & OSCCTRL_STATUS_OSC16MRDY)) { }
}

void gclk_saml11_enable_channel(uint8_t periph_id)
{
    GCLK_PCHCTRL(periph_id) = GCLK_PCHCTRL_GEN_GCLK0 | GCLK_PCHCTRL_CHEN;
    while (!(GCLK_PCHCTRL(periph_id) & GCLK_PCHCTRL_CHEN)) { }
}

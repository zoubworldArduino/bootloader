/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_clock_saml22.c
 * \brief SAML22 OSC16M → 16 MHz core; GCLK generic-clock channel enable (PCHCTRL).
 *        At reset OSC16M runs at 4 MHz (FSEL=0) and feeds GCLK0; we bump it to its
 *        16 MHz range so the SERCOM has a comfortable baud reference. Identical
 *        OSC16M/GCLK plumbing as the SAML21.
 */
#include "mcu.h"
#include "driver_clock_saml22.h"

void clock_saml22_init(void)
{
    /* OSC16M is enabled at reset and sources GCLK0 (GCLK_MAIN). Select the 16 MHz
     * range; the change is glitch-free on this RC oscillator. */
    OSCCTRL->OSC16MCTRL.reg = OSCCTRL_OSC16MCTRL_ENABLE | OSCCTRL_OSC16MCTRL_FSEL_16;
    while (!(OSCCTRL->STATUS.reg & OSCCTRL_STATUS_OSC16MRDY)) { }
    /* GCLK generator 0 already runs from OSC16M → CPU now at 16 MHz. */
}

void gclk_saml22_enable_channel(uint8_t periph_id)
{
    GCLK->PCHCTRL[periph_id].reg = GCLK_PCHCTRL_GEN_GCLK0 | GCLK_PCHCTRL_CHEN;
    while (!(GCLK->PCHCTRL[periph_id].reg & GCLK_PCHCTRL_CHEN)) { }
}

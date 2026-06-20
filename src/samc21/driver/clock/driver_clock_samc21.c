/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_clock_samc21.c
 * \brief SAMC21 OSC48M → 8 MHz core; GCLK generic-clock channel enable (PCHCTRL).
 */
#include "mcu.h"
#include "driver_clock_samc21.h"

void clock_samc21_init(void)
{
    /* OSC48M is the reset main clock; divide it to 8 MHz (48 / (5+1)). */
    OSCCTRL->OSC48MDIV.reg = OSCCTRL_OSC48MDIV_DIV(5);
    while (OSCCTRL->OSC48MSYNCBUSY.reg & OSCCTRL_OSC48MSYNCBUSY_OSC48MDIV) { }
    /* GCLK generator 0 is already sourced from OSC48M → CPU now at 8 MHz. */
}

void gclk_samc21_enable_channel(uint8_t periph_id)
{
    GCLK->PCHCTRL[periph_id].reg = GCLK_PCHCTRL_GEN_GCLK0 | GCLK_PCHCTRL_CHEN;
    while (!(GCLK->PCHCTRL[periph_id].reg & GCLK_PCHCTRL_CHEN)) { }
}

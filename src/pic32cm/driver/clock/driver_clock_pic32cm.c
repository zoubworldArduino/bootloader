/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_clock_pic32cm.c
 * \brief PIC32CM minimal clock bring-up, FLAT register style. Keeps the internal
 *        reset oscillator (GCLK0 → core at PIC32CM_CORE_HZ) and enables GCLK
 *        peripheral channels for the SERCOM core clock. Shared by the PIC32CM MC
 *        (M0+, OSC48M÷12) and LS (M23, OSC16M reset divider) ports.
 */
#include "mcu.h"
#include "driver_clock_pic32cm.h"

void clock_pic32cm_init(void)
{
    /* The internal reset oscillator already drives GCLK generator 0 → the core.
     * Just wait until it reports ready before relying on its clock. */
    while (!(OSCCTRL_STATUS & OSCCTRL_STATUS_OSCRDY)) { }
}

void gclk_pic32cm_enable_channel(uint8_t periph_id)
{
    GCLK_PCHCTRL(periph_id) = GCLK_PCHCTRL_GEN_GCLK0 | GCLK_PCHCTRL_CHEN;
    while (!(GCLK_PCHCTRL(periph_id) & GCLK_PCHCTRL_CHEN)) { }
}

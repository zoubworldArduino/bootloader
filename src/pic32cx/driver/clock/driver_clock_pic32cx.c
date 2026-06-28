/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_clock_pic32cx.c
 * \brief PIC32CX-SG minimal clock bring-up, FLAT register style. Keeps the DFLL48M
 *        open-loop reset clock (48 MHz on GCLK0 → Cortex-M4F core) and enables
 *        GCLK peripheral channels for the SERCOM core clock.
 */
#include "mcu.h"
#include "driver_clock_pic32cx.h"

void clock_pic32cx_init(void)
{
    /* DFLL48M (open-loop) already drives GCLK generator 0 → the core at reset.
     * Wait until it reports ready before relying on its clock. */
    while (!(OSCCTRL_STATUS & OSCCTRL_STATUS_DFLLRDY)) { }
}

void gclk_pic32cx_enable_channel(uint8_t periph_id)
{
    GCLK_PCHCTRL(periph_id) = GCLK_PCHCTRL_GEN_GCLK0 | GCLK_PCHCTRL_CHEN;
    while (!(GCLK_PCHCTRL(periph_id) & GCLK_PCHCTRL_CHEN)) { }
}

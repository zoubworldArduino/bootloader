/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_clock_same51.c
 * \brief SAME51 clock: keep the 48 MHz DFLL48M reset clock; enable a peripheral
 *        generic-clock channel from GCLK0 (PCHCTRL), same newer-gen plumbing as
 *        SAMC21. No PLL/120 MHz bring-up is needed for the bootloader.
 */
#include "mcu.h"
#include "driver_clock_same51.h"

void clock_same51_init(void)
{
    /* Nothing to do: at reset DFLL48M runs open-loop and feeds GCLK0 (GCLK_MAIN),
     * so the core is already at SAME51_CORE_HZ. Flash wait states are configured by
     * the NVMCTRL driver (AUTOWS). Left as a documented hook for symmetry. */
}

void gclk_same51_enable_channel(uint8_t periph_id)
{
    GCLK->PCHCTRL[periph_id].reg = GCLK_PCHCTRL_GEN_GCLK0 | GCLK_PCHCTRL_CHEN;
    while (!(GCLK->PCHCTRL[periph_id].reg & GCLK_PCHCTRL_CHEN)) { }
}

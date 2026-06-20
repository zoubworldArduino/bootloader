/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_gclk_U2102.c
 * \brief ATSAMD20 GCLK + OSC8M bring-up (8 MHz), minimal for the bootloader.
 */
#include "samd20j18.h"
#include "driver_gclk_U2102.h"

void gclk_u2102_init_8mhz(void)
{
    /* OSC8M: clear the reset /8 prescaler so the core runs at the full 8 MHz. */
    SYSCTRL->OSC8M.bit.PRESC = 0;
    SYSCTRL->OSC8M.bit.ONDEMAND = 0;
    SYSCTRL->OSC8M.bit.ENABLE = 1;
    while (!SYSCTRL->PCLKSR.bit.OSC8MRDY) { }

    /* GCLK generator 0 (GCLKMAIN) is already sourced from OSC8M at reset; the CPU
     * therefore runs at 8 MHz. Nothing else required for a polled bootloader. */
}

void gclk_u2102_enable_channel(uint8_t channel_id)
{
    /* Route GCLK generator 0 to the requested peripheral channel. */
    GCLK->CLKCTRL.reg = (uint16_t)(GCLK_CLKCTRL_ID(channel_id)
                                 | GCLK_CLKCTRL_GEN_GCLK0
                                 | GCLK_CLKCTRL_CLKEN);
    while (GCLK->STATUS.bit.SYNCBUSY) { }
}

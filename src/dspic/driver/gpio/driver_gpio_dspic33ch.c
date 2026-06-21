/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file driver_gpio_dspic33ch.c \brief dsPIC33CH GPIO status LED (16-bit DSC).
 *  UNVERIFIED. TRIS=0 → output; drive via LAT. Port/bit from config (PORTD by default). */
#include "dspic33ch_regs.h"
#include "config.h"
#include "driver_gpio_dspic33ch.h"

void dspic_led_init(void)
{
    DSP_TRISD &= (uint16_t)~(1u << BL_LED_BIT);   /* 0 = output */
}

void dspic_led(bool on)
{
    if (on) DSP_LATD |=  (uint16_t)(1u << BL_LED_BIT);
    else    DSP_LATD &= (uint16_t)~(1u << BL_LED_BIT);
}

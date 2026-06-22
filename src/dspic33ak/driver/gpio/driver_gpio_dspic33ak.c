/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file driver_gpio_dspic33ak.c \brief dsPIC33AK GPIO status LED (dsPIC33A core).
 *  TRIS=0 → output; drive via LAT. Port/bit from config (PORTA by default).
 *  ⚠️ The exact LED pin is board-specific (TODO HW). */
#include "dspic33ak_regs.h"
#include "config.h"
#include "driver_gpio_dspic33ak.h"

void dspic_led_init(void)
{
    DSP_TRISA &= (uint32_t)~(1u << BL_LED_BIT);   /* 0 = output */
}

void dspic_led(bool on)
{
    if (on) DSP_LATA |=  (uint32_t)(1u << BL_LED_BIT);
    else    DSP_LATA &= (uint32_t)~(1u << BL_LED_BIT);
}

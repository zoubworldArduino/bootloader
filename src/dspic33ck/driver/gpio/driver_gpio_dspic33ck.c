/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file driver_gpio_dspic33ck.c \brief dsPIC33CK GPIO status LED (16-bit DSC).
 *  TRIS=0 → output; drive via LAT. Port/bit from config (PORTB by default). */
#include "dspic33ck_regs.h"
#include "config.h"
#include "driver_gpio_dspic33ck.h"

void dspic_led_init(void)
{
    DSP_TRISB &= (uint16_t)~(1u << BL_LED_BIT);   /* 0 = output */
}

void dspic_led(bool on)
{
    if (on) DSP_LATB |=  (uint16_t)(1u << BL_LED_BIT);
    else    DSP_LATB &= (uint16_t)~(1u << BL_LED_BIT);
}

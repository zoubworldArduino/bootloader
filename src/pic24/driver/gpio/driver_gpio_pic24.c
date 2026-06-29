/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file driver_gpio_pic24.c \brief PIC24F/H/E GPIO status LED (16-bit). UNVERIFIED.
 *  TRIS=0 → output; drive via LAT. Port/bit from config (PORTD by default). */
#include "pic24_regs.h"
#include "config.h"
#include "driver_gpio_pic24.h"

void pic24_led_init(void)
{
    PIC24_TRISD &= (uint16_t)~(1u << BL_LED_BIT);   /* 0 = output */
}

void pic24_led(bool on)
{
    if (on) PIC24_LATD |=  (uint16_t)(1u << BL_LED_BIT);
    else    PIC24_LATD &= (uint16_t)~(1u << BL_LED_BIT);
}

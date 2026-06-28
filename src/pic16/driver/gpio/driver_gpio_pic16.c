/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file driver_gpio_pic16.c \brief PIC16F1 status LED. Pin is set by config.h
 *  (BL_LED_TRIS / BL_LED_LAT / BL_LED_ANSEL / BL_LED_BIT). */
#include "pic16f1_regs.h"
#include "config.h"
#include "driver_gpio_pic16.h"

void pic16_led_init(void)
{
    BL_LED_ANSEL &= (uint8_t)~(1u << BL_LED_BIT);   /* digital            */
    BL_LED_TRIS  &= (uint8_t)~(1u << BL_LED_BIT);   /* drive pin as output*/
    BL_LED_LAT   &= (uint8_t)~(1u << BL_LED_BIT);   /* start low          */
}

void pic16_led(bool on)
{
    if (on) BL_LED_LAT |= (uint8_t)(1u << BL_LED_BIT);
    else    BL_LED_LAT &= (uint8_t)~(1u << BL_LED_BIT);
}

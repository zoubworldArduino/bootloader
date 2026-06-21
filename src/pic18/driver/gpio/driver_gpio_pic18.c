/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file driver_gpio_pic18.c \brief PIC18F46K50 status LED on PORTB. UNVERIFIED. */
#include "pic18f46k50_regs.h"
#include "config.h"
#include "driver_gpio_pic18.h"

void pic18_led_init(void)
{
    TRISB &= (uint8_t)~(1u << BL_LED_BIT);   /* drive the LED pin as output */
    LATB  &= (uint8_t)~(1u << BL_LED_BIT);   /* start low                   */
}

void pic18_led(bool on)
{
    if (on) LATB |= (uint8_t)(1u << BL_LED_BIT);
    else    LATB &= (uint8_t)~(1u << BL_LED_BIT);
}

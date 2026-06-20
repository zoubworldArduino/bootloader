/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file driver_gpio_uc3.c \brief AT32UC3 GPIO status LED (AVR32). UNVERIFIED. */
#include "uc3_regs.h"
#include "config.h"
#include "driver_gpio_uc3.h"
void uc3_led_init(void)
{
    UC3_GPIO_GPER(BL_LED_PORT) |= (1u << BL_LED_BIT);   /* GPIO control */
    UC3_GPIO_ODER(BL_LED_PORT) |= (1u << BL_LED_BIT);   /* output driver */
}
void uc3_led(bool on)
{
    if (on) UC3_GPIO_OVRS(BL_LED_PORT) = (1u << BL_LED_BIT);
    else    UC3_GPIO_OVRC(BL_LED_PORT) = (1u << BL_LED_BIT);
}

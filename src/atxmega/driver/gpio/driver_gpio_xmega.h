/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_gpio_xmega.h
 * \brief ATxmega status LED via the PORT peripheral (DIRSET/OUTSET/OUTCLR).
 */
#ifndef DRIVER_GPIO_XMEGA_H
#define DRIVER_GPIO_XMEGA_H

#include "bl_types.h"

void avr_led_init(void);
void avr_led(bool on);

#endif /* DRIVER_GPIO_XMEGA_H */

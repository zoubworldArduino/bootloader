/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_gpio_avr.h
 * \brief ATmega GPIO for the status LED (Arduino Uno LED = PB5/D13).
 */
#ifndef DRIVER_GPIO_AVR_H
#define DRIVER_GPIO_AVR_H

#include "bl_types.h"

void avr_led_init(void);
void avr_led(bool on);

#endif /* DRIVER_GPIO_AVR_H */

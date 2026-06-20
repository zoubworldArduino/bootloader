/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_gpio_avr.c
 * \brief ATmega status LED on PB5 (Arduino Uno D13).
 */
#include "mcu.h"
#include "driver_gpio_avr.h"

void avr_led_init(void) { DDRB |= (1 << PB5); }
void avr_led(bool on)   { if (on) PORTB |= (1 << PB5); else PORTB &= (uint8_t)~(1 << PB5); }

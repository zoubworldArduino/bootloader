/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_gpio_avr.c
 * \brief ATmega status LED on PB5 (Arduino Uno D13).
 */
#include "mcu.h"
#include "config.h"
#include "driver_gpio_avr.h"

/* LED on PORTB, bit from config (Uno=PB5, Mega=PB7). Shared across AVR family. */
#ifndef BL_LED_BIT
#define BL_LED_BIT 5
#endif

void avr_led_init(void) { DDRB |= (uint8_t)(1 << BL_LED_BIT); }
void avr_led(bool on)   { if (on) PORTB |= (uint8_t)(1 << BL_LED_BIT); else PORTB &= (uint8_t)~(1 << BL_LED_BIT); }

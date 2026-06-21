/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_gpio_avr_portd.c
 * \brief AT90USB1287 status LED on PORTD (AT90USBKEY/Teensy++ class boards drive
 *        their LEDs from PORTD). Bit picked by BL_LED_BIT (default PD7). Same
 *        avr_led_init()/avr_led() contract as the ATmega328P PORTB driver.
 */
#include "mcu.h"
#include "config.h"
#include "driver_gpio_avr.h"

#ifndef BL_LED_BIT
#define BL_LED_BIT 7
#endif

void avr_led_init(void) { DDRD |= (uint8_t)(1 << BL_LED_BIT); }
void avr_led(bool on)   { if (on) PORTD |= (uint8_t)(1 << BL_LED_BIT); else PORTD &= (uint8_t)~(1 << BL_LED_BIT); }

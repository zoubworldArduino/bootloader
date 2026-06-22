/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_gpio_xmega.c
 * \brief ATxmega status LED through the PORT peripheral.
 *
 * The LED port/bit are configurable (config.h: BL_LED_PORT / BL_LED_BIT). Default
 * is PORTR pin 0 (PR0), the LED bank on the Atmel XMEGA-A3 Xplained reference board
 * for this TQFP/QFN-64-1 group. XMEGA PORTs use atomic set/clear sub-registers:
 * DIRSET (drive), OUTSET (high), OUTCLR (low).
 */
#include "mcu.h"
#include "config.h"
#include "driver_gpio_xmega.h"

#ifndef BL_LED_PORT
#define BL_LED_PORT PORTR
#endif
#ifndef BL_LED_BIT
#define BL_LED_BIT  0u
#endif

void avr_led_init(void) { BL_LED_PORT.DIRSET = (uint8_t)(1u << BL_LED_BIT); }

void avr_led(bool on)
{
    if (on) BL_LED_PORT.OUTSET = (uint8_t)(1u << BL_LED_BIT);
    else    BL_LED_PORT.OUTCLR = (uint8_t)(1u << BL_LED_BIT);
}

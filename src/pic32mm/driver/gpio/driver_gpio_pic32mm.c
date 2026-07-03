/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file driver_gpio_pic32mm.c \brief PIC32MM (GPM/GPL) GPIO status LED (microMIPS).
 *  PORTB bit BL_LED_BIT (PLACEHOLDER — confirm per board; the PIC32MM Curiosity board
 *  drives its LEDs on PORTB/PORTC). PORTB is present on every GPM/GPL pin-count
 *  (unlike PORTD which only exists on the 48/64-pin parts). TRISx=0 → output; drive
 *  via the LATx SET/CLR atomic registers. */
#include "pic32mm_regs.h"
#include "config.h"
#include "driver_gpio_pic32mm.h"

void pic32_led_init(void)
{
    TRISBCLR = (1u << BL_LED_BIT);   /* 0 = output */
}

void pic32_led(bool on)
{
    if (on) LATBSET = (1u << BL_LED_BIT);
    else    LATBCLR = (1u << BL_LED_BIT);
}

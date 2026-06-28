/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file driver_gpio_pic32mz.c \brief PIC32MZ2048EFH100 GPIO status LED (MIPS32).
 *  PORTD bit BL_LED_BIT (PLACEHOLDER — confirm per board; the PIC32MZ EF Starter Kit
 *  drives LEDs on PORTH, the Curiosity board on PORTE). TRISx=0 → output; drive via
 *  the LATx SET/CLR atomic registers. */
#include "pic32mz_regs.h"
#include "config.h"
#include "driver_gpio_pic32mz.h"

void pic32_led_init(void)
{
    TRISDCLR = (1u << BL_LED_BIT);   /* 0 = output */
}

void pic32_led(bool on)
{
    if (on) LATDSET = (1u << BL_LED_BIT);
    else    LATDCLR = (1u << BL_LED_BIT);
}

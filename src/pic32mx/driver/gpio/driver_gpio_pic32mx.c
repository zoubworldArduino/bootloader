/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file driver_gpio_pic32mx.c \brief PIC32MX795 GPIO status LED (MIPS32).
 *  PORTD bit BL_LED_BIT (RD0 on the Explorer16 by default — confirm per board).
 *  TRISx=0 → output; drive via the LATx SET/CLR atomic registers. */
#include "pic32mx_regs.h"
#include "config.h"
#include "driver_gpio_pic32mx.h"

void pic32_led_init(void)
{
    TRISDCLR = (1u << BL_LED_BIT);   /* 0 = output */
}

void pic32_led(bool on)
{
    if (on) LATDSET = (1u << BL_LED_BIT);
    else    LATDCLR = (1u << BL_LED_BIT);
}

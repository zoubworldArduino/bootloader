/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file driver_gpio_pic32mk.c \brief PIC32MK1024MCF064 GPIO status LED (MIPS32).
 *  PORTC bit BL_LED_BIT (PLACEHOLDER — confirm per board; the PIC32MK GP/MC
 *  development boards expose LEDs on different ports). TRISx=0 → output; drive via the
 *  LATx SET/CLR atomic registers. */
#include "pic32mk_regs.h"
#include "config.h"
#include "driver_gpio_pic32mk.h"

void pic32_led_init(void)
{
    TRISCCLR = (1u << BL_LED_BIT);   /* 0 = output */
}

void pic32_led(bool on)
{
    if (on) LATCSET = (1u << BL_LED_BIT);
    else    LATCCLR = (1u << BL_LED_BIT);
}

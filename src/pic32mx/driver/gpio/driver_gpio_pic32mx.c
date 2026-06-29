/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file driver_gpio_pic32mx.c \brief PIC32MX GPIO status LED (MIPS32).
 *  Port letter BL_LED_PORT (default D — RD0 on the Explorer16 / MX795 100-pin),
 *  bit BL_LED_BIT. The small 28/44-pin MX 1xx/2xx parts have no PORTD, so their
 *  config.h selects an existing port (e.g. B). TRISx=0 → output; drive via the
 *  LATx SET/CLR atomic registers. */
#include "pic32mx_regs.h"
#include "config.h"
#include "driver_gpio_pic32mx.h"

#ifndef BL_LED_PORT
#define BL_LED_PORT D            /* PORTD exists on the 100-pin MX795 reference */
#endif

/* Build the TRISxCLR / LATxSET / LATxCLR SFR names from the BL_LED_PORT letter. */
#define BL__CAT3(a, b, c) a##b##c
#define BL__REG3(a, b, c) BL__CAT3(a, b, c)
#define BL_LED_TRISCLR    BL__REG3(TRIS, BL_LED_PORT, CLR)
#define BL_LED_LATSET     BL__REG3(LAT,  BL_LED_PORT, SET)
#define BL_LED_LATCLR     BL__REG3(LAT,  BL_LED_PORT, CLR)

void pic32_led_init(void)
{
    BL_LED_TRISCLR = (1u << BL_LED_BIT);   /* 0 = output */
}

void pic32_led(bool on)
{
    if (on) BL_LED_LATSET = (1u << BL_LED_BIT);
    else    BL_LED_LATCLR = (1u << BL_LED_BIT);
}

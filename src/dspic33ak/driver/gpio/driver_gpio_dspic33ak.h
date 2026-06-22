/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file driver_gpio_dspic33ak.h \brief dsPIC33AK GPIO LED (dsPIC33A core). */
#ifndef DRIVER_GPIO_DSPIC33AK_H
#define DRIVER_GPIO_DSPIC33AK_H
#include "bl_types.h"
void dspic_led_init(void);
void dspic_led(bool on);
#endif

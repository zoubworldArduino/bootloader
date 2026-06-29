/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file driver_gpio_dspic33e.h \brief dsPIC33E GPIO LED (16-bit DSC). */
#ifndef DRIVER_GPIO_DSPIC33E_H
#define DRIVER_GPIO_DSPIC33E_H
#include "bl_types.h"
void dspic_led_init(void);
void dspic_led(bool on);
#endif

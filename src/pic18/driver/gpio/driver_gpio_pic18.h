/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file driver_gpio_pic18.h \brief PIC18F46K50 status LED. */
#ifndef DRIVER_GPIO_PIC18_H
#define DRIVER_GPIO_PIC18_H
#include "bl_types.h"
void pic18_led_init(void);
void pic18_led(bool on);
#endif

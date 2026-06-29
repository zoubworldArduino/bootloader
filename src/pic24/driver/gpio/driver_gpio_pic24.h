/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file driver_gpio_pic24.h \brief PIC24F/H/E GPIO LED (16-bit). */
#ifndef DRIVER_GPIO_PIC24_H
#define DRIVER_GPIO_PIC24_H
#include "bl_types.h"
void pic24_led_init(void);
void pic24_led(bool on);
#endif

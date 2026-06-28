/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file driver_gpio_pic16.h \brief PIC16F1 status LED. */
#ifndef DRIVER_GPIO_PIC16_H
#define DRIVER_GPIO_PIC16_H
#include "bl_types.h"
void pic16_led_init(void);
void pic16_led(bool on);
#endif

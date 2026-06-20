/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file driver_gpio_uc3.h \brief AT32UC3 GPIO LED (AVR32). */
#ifndef DRIVER_GPIO_UC3_H
#define DRIVER_GPIO_UC3_H
#include "bl_types.h"
void uc3_led_init(void);
void uc3_led(bool on);
#endif

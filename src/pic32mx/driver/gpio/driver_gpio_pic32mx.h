/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file driver_gpio_pic32mx.h \brief PIC32MX795 GPIO status LED (MIPS32). */
#ifndef DRIVER_GPIO_PIC32MX_H
#define DRIVER_GPIO_PIC32MX_H
#include "bl_types.h"
void pic32_led_init(void);
void pic32_led(bool on);
#endif

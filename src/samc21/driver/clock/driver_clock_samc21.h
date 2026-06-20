/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_clock_samc21.h
 * \brief SAMC21 clock bring-up (newer-gen: OSCCTRL/OSC48M + GCLK PCHCTRL[] + MCLK),
 *        kept minimal for the bootloader. Core runs at 8 MHz (OSC48M / 6).
 */
#ifndef DRIVER_CLOCK_SAMC21_H
#define DRIVER_CLOCK_SAMC21_H

#include "bl_types.h"

#define SAMC21_CORE_HZ   8000000u

void clock_samc21_init(void);
void gclk_samc21_enable_channel(uint8_t periph_id);

#endif /* DRIVER_CLOCK_SAMC21_H */

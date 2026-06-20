/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_clock_same51.h
 * \brief SAME51 clock bring-up, kept minimal for the bootloader. The device boots
 *        at 48 MHz from the DFLL48M in open-loop (DFLL enabled at reset, GCLK0 =
 *        GCLK_MAIN sourced from it), so the bootloader keeps that reset clock and
 *        only wires peripheral generic clocks via GCLK PCHCTRL (newer-gen, like
 *        SAMC21). Core clock therefore stays 48 MHz.
 */
#ifndef DRIVER_CLOCK_SAME51_H
#define DRIVER_CLOCK_SAME51_H

#include "bl_types.h"

#define SAME51_CORE_HZ   48000000u   /* DFLL48M open-loop, reset default */

void clock_same51_init(void);
void gclk_same51_enable_channel(uint8_t periph_id);

#endif /* DRIVER_CLOCK_SAME51_H */

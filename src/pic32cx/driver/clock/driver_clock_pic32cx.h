/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_clock_pic32cx.h
 * \brief PIC32CX-SG clock bring-up (DFLL48M open-loop reset clock + GCLK PCHCTRL[] +
 *        MCLK), FLAT register style, kept minimal for the polled bootloader.
 *
 * At reset the DFLL48M runs open-loop and feeds GCLK generator 0 (GCLK_MAIN) → the
 * Cortex-M4F core at 48 MHz, fast enough for the polled USART bootloader, so the
 * core clock tree is left at its reset state. The only active work is enabling a
 * peripheral channel (PCHCTRL) for the SERCOM core clock.
 */
#ifndef DRIVER_CLOCK_PIC32CX_H
#define DRIVER_CLOCK_PIC32CX_H

#include "bl_types.h"

#define PIC32CX_CORE_HZ   PIC32CX_GCLK0_HZ   /* 48 MHz DFLL48M reset clock        */

/** Keep the DFLL48M reset clock (48 MHz on GCLK0 → core); ensure it is ready. */
void clock_pic32cx_init(void);
/** Enable a GCLK peripheral channel (PCHCTRL) sourced from generator 0. */
void gclk_pic32cx_enable_channel(uint8_t periph_id);

#endif /* DRIVER_CLOCK_PIC32CX_H */

/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_clock_pic32cm.h
 * \brief PIC32CM clock bring-up (internal reset oscillator on GCLK0 + GCLK
 *        PCHCTRL[] + MCLK), FLAT register style, kept minimal for the polled
 *        bootloader. Shared by the PIC32CM MC (M0+) and LS (M23) ports.
 *
 * At reset the internal RC oscillator feeds GCLK generator 0 (GCLK_MAIN) → the core
 * at PIC32CM_CORE_HZ, fast enough for the polled USART bootloader, so the core clock
 * tree is left at its reset state. The only active work is enabling a peripheral
 * channel (PCHCTRL) for the SERCOM core clock.
 */
#ifndef DRIVER_CLOCK_PIC32CM_H
#define DRIVER_CLOCK_PIC32CM_H

#include "bl_types.h"

/** Keep the reset oscillator (GCLK0 → core); ensure it is ready. */
void clock_pic32cm_init(void);
/** Enable a GCLK peripheral channel (PCHCTRL) sourced from generator 0. */
void gclk_pic32cm_enable_channel(uint8_t periph_id);

#endif /* DRIVER_CLOCK_PIC32CM_H */

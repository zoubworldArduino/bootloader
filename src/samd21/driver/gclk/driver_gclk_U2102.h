/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_gclk_U2102.h
 * \brief SAMD21 Generic Clock Controller driver (IP GCLK, Microchip module U2102).
 *
 * Driver layer (A): minimal clock-tree bring-up used by hal_clock_init — route
 * generators to the CPU (48 MHz via DFLL) and to peripherals (SERCOM, ADC...).
 * Kept intentionally small for the bootloader (no full clock manager).
 * Shared by any CPU carrying GCLK U2102.
 */
#ifndef DRIVER_GCLK_U2102_H
#define DRIVER_GCLK_U2102_H

#include "bl_types.h"

/** Bring the main clock to 48 MHz (DFLL48M → GCLK0 → CPU). */
void gclk_u2102_init_48mhz(void);
/** Feed a peripheral generic clock (gen → peripheral channel id). */
void gclk_u2102_enable_peripheral(uint8_t gen, uint8_t periph_id);

#endif /* DRIVER_GCLK_U2102_H */

/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_gclk_U2102.h
 * \brief ATSAMD20 Generic Clock Controller driver (IP GCLK, Microchip module U2102).
 *
 * Driver layer (A): minimal clock bring-up for the bootloader — run the core from
 * OSC8M at 8 MHz and feed a SERCOM peripheral channel from GCLK generator 0.
 * Small on purpose (no DFLL48M). Shared by any CPU carrying GCLK U2102.
 */
#ifndef DRIVER_GCLK_U2102_H
#define DRIVER_GCLK_U2102_H

#include "bl_types.h"

/** Core clock produced by gclk_u2102_init_8mhz(). */
#define GCLK_U2102_CORE_HZ   8000000u

/** Set OSC8M to 8 MHz and route it to GCLK generator 0 (GCLKMAIN). */
void gclk_u2102_init_8mhz(void);
/** Connect GCLK generator 0 to a peripheral clock channel (e.g. SERCOMx_CORE). */
void gclk_u2102_enable_channel(uint8_t channel_id);

#endif /* DRIVER_GCLK_U2102_H */

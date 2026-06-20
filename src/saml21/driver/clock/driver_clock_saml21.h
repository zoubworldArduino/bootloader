/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_clock_saml21.h
 * \brief SAML21 clock bring-up (low-power family: OSCCTRL/OSC16M + GCLK PCHCTRL +
 *        MCLK), kept minimal for the bootloader. Core runs at 16 MHz (OSC16M, FSEL
 *        = 16 MHz). Same newer-gen GCLK/MCLK plumbing as SAMC21, different RC
 *        oscillator (OSC16M vs OSC48M).
 */
#ifndef DRIVER_CLOCK_SAML21_H
#define DRIVER_CLOCK_SAML21_H

#include "bl_types.h"

#define SAML21_CORE_HZ   16000000u

void clock_saml21_init(void);
void gclk_saml21_enable_channel(uint8_t periph_id);

#endif /* DRIVER_CLOCK_SAML21_H */

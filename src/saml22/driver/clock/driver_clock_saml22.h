/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_clock_saml22.h
 * \brief SAML22 clock bring-up (low-power family: OSCCTRL/OSC16M + GCLK PCHCTRL +
 *        MCLK), kept minimal for the bootloader. Core runs at 16 MHz (OSC16M,
 *        FSEL = 16 MHz). Same newer-gen GCLK/MCLK plumbing and OSC16M oscillator as
 *        the SAML21; the SAML22 differs only in peripheral base addresses and a
 *        4-instance SERCOM set (handled by the device header / SERCOM driver).
 */
#ifndef DRIVER_CLOCK_SAML22_H
#define DRIVER_CLOCK_SAML22_H

#include "bl_types.h"

#define SAML22_CORE_HZ   16000000u

void clock_saml22_init(void);
void gclk_saml22_enable_channel(uint8_t periph_id);

#endif /* DRIVER_CLOCK_SAML22_H */

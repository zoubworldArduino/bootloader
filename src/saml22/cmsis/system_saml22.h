/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file system_saml22.h
 * \brief Minimal CMSIS system header for the SAML22. The bootloader brings the clock
 *        up itself (driver_clock_saml22) and provides its own Cortex-M0+ startup, so
 *        SystemInit()/SystemCoreClockUpdate() are only declared for API symmetry; no
 *        system_saml22.c is compiled. SystemCoreClock reflects the OSC16M 16 MHz core.
 */
#ifndef SYSTEM_SAML22_H
#define SYSTEM_SAML22_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

extern uint32_t SystemCoreClock;   /*!< System Clock Frequency (Core Clock) */

void SystemInit(void);
void SystemCoreClockUpdate(void);

#ifdef __cplusplus
}
#endif

#endif /* SYSTEM_SAML22_H */

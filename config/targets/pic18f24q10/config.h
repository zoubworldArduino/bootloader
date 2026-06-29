/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file config.h
 *  \brief PIC18F24Q10 (Microchip modern NVM-controller PIC18). REAL build target —
 *         compiled with XC8 v3.10 + the PIC18F-K/Q DFP (see scripts/build_xc_pic18.sh).
 *         Flash size / NVM engine / serial IP are selected per part in
 *         src/pic18/regs/pic18_modern_regs.h from the real DFP register set.
 *
 *  These BL_* values are shared by the whole K40/K42/Q10/Q43 set: a 2 KB bootloader
 *  at the bottom of flash, application relocated above it. The smallest member
 *  (16 KB) still leaves ample room; alignment (0x800) is a multiple of every family's
 *  erase page (64/128/256 B).
 */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H

#define BL_APP_BASE      0x000800u   /* application start (after 2 KB bootloader) */
#define BL_REGION_SIZE   0x000800u   /* reserved bootloader region (2 KB)         */

#define BL_LED_BIT       0u          /* RB0 (TODO: actual board LED pin)          */

#define BL_UART_FOSC     64000000u   /* HFINTOSC 64 MHz (set in hal_clock_init)   */
#define BL_UART_BAUD     57600u

#endif /* BL_CONFIG_H */

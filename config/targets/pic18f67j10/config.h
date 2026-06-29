/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file config.h
 *  \brief PIC18F67J10 (J-flash self-write, no EEPROM, fixed-pin EUSART1). REAL build target — XC8 v3.10 + PIC18F-J DFP.
 *         NVM engine / serial IP / flash size are selected per part in
 *         src/pic18/regs/pic18_modern_regs.h from the real DFP register set.
 *         UNVERIFIED on hardware — see src/pic18/README.md.
 */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H

#define BL_APP_BASE      0x000800u   /* application start (after 2 KB bootloader) */
#define BL_REGION_SIZE   0x000800u   /* reserved bootloader region (2 KB)         */

#define BL_LED_BIT       0u          /* RB0 (TODO: actual board LED pin)          */

#define BL_UART_FOSC     8000000u    /* system clock (from CONFIG osc) — sets BRG  */
#define BL_UART_BAUD     57600u

#endif /* BL_CONFIG_H */

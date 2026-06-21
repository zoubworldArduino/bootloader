/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file config.h \brief dsPIC33CH512MP508 (16-bit DSC, master core).
 *  UNVERIFIED — no XC16 toolchain here. See src/dspic/README.md.
 *
 *  Addresses are in the bootloader's *byte* view of program flash (4 bytes per
 *  24-bit instruction word). The bootloader occupies the low region (containing the
 *  reset GOTO + IVT); the application starts at BL_APP_BASE. On a real XC16 build the
 *  linker script must place this bootloader at PC=0 and reserve the app region.
 */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H
#define BL_APP_BASE      0x00002000u   /* app region start (byte view)            */
#define BL_REGION_SIZE   0x00002000u   /* 8 KB reserved bootloader region (bytes) */
#define BL_LED_BIT       0u            /* PORTD bit for status LED (TODO: board)  */
#define BL_UART_FCY      60000000u     /* instruction clock Fcy (TODO: PLL setup) */
#define BL_UART_BAUD     57600u
#endif

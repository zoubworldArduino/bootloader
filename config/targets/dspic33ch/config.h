/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file config.h \brief dsPIC33CH master-core family (16-bit DSC).
 *  Shared by every 33CH MP50x sibling — the master-core IP, drivers and this
 *  bootloader region are identical; siblings differ only in total flash/RAM + pins.
 *  DFP-derived master-core geometry (XC16 v2.10 gld / dsPIC33CH-MP_DFP 1.15.378):
 *    33CH512MP508 : prog 0x000200-0x057F00, RAM 0x1000-0xD000 (48 KB)  [80-pin]
 *    33CH512MP505 : prog 0x000200-0x057F00, RAM 0x1000-0xD000 (48 KB)  [64-pin] (== MP508 map)
 *    33CH128MP506 : prog 0x000200-0x015F00, RAM 0x1000-0x5000 (16 KB)  [48-pin]
 *    33CH128MP508 : prog 0x000200-0x015F00, RAM 0x1000-0x5000 (16 KB)  [80-pin]
 *  (No 33CH512MP503 exists — the 503 pin-set is 64/128 KB only.)
 *  REAL builds via scripts/build_xc_dspic.sh blhex <PART>.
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

/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file config.h \brief dsPIC33E "EP" family (16-bit DSC, enhanced dsPIC33E core).
 *  Shared by the EP MU806/GP806/MC506/MC806 siblings — same core, drivers and
 *  bootloader region; the MU(USB)/GP(general)/MC(motor) suffix selects on-chip
 *  peripherals that do not touch the bootloader path. DFP geometry (XC16 v2.10 gld):
 *    33EP256MU806 : prog PC 0x000200-0x02AC00 (256 KB), RAM 0x1000-0x8000 (28 KB)
 *    33EP512GP806 : prog PC 0x000200-0x055800 (512 KB), RAM 0x1000-0xE000 (52 KB)
 *    33EP256MC506 : prog PC 0x000200-0x02AFEC (256 KB), RAM 0x1000-0x9000 (28 KB)
 *    33EP512MC806 : prog PC 0x000200-0x055800 (512 KB), RAM 0x1000-0xE000 (52 KB)
 *  (No 33EP512MU806 / 256GP806 part exists in the XC16 v2.10 device set.)
 *  REAL builds via scripts/build_xc_dspic33e.sh blhex <PART>.
 *
 *  Addresses are in the bootloader's *byte* view of program flash (4 bytes per 24-bit
 *  instruction word). The bootloader occupies the low region (reset GOTO + IVT).
 */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H
#define BL_APP_BASE      0x00002000u   /* app region start (byte view)            */
#define BL_REGION_SIZE   0x00002000u   /* 8 KB reserved bootloader region (bytes) */
#define BL_LED_BIT       0u            /* PORTB bit for status LED (TODO: board)  */
#define BL_UART_FCY      70000000u     /* instruction clock Fcy (33E max ~70 MHz) */
#define BL_UART_BAUD     57600u
#endif

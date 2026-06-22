/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file config.h \brief dsPIC33AK family (dsPIC33A core, NEW generation).
 *  Pin-compatible group "TQFP/QFN-64-4": dsPIC33AK{256,512}{MC,MPS}{206,506}.
 *  Default build device: dsPIC33AK512MC206 (overridable in the build script).
 *
 *  REAL build with Microchip XC-DSC v3.31.01 (free mode) + the dsPIC33AK-MC DFP.
 *  See src/dspic33ak/README.md.
 *
 *  Addresses are the bootloader's *byte* view of program flash (4 bytes per 24-bit
 *  instruction word). The bootloader sits in the low program region (reset/IVT);
 *  the application starts at BL_APP_BASE. On the real XC-DSC build the device
 *  linker script (p33AK<part>.gld) places reset @ 0x800000 and the program window
 *  @ 0x801000; the app region is reserved there.
 */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H
#define BL_APP_BASE      0x00002000u   /* app region start (byte view)            */
#define BL_REGION_SIZE   0x00002000u   /* 8 KB reserved bootloader region (bytes) */
#define BL_LED_BIT       0u            /* PORTA bit for status LED (TODO: board)  */
#define BL_UART_FCY      100000000u    /* instruction clock Fcy (TODO: PLL setup) */
#define BL_UART_BAUD     115200u
#endif

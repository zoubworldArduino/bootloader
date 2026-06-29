/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file config.h \brief dsPIC33CK family (16-bit DSC, single-core dsPIC33C).
 *  Shared by the CK64 MP/MC siblings — same core, drivers and bootloader region; the
 *  MP(general)/MC(motor) suffix selects peripherals that do not touch the bootloader
 *  path. DFP geometry (XC16 v2.10 gld):
 *    33CK64MP105 / 33CK64MC105 : prog PC 0x000200-0x00AF00 (64 KB), RAM 0x1000-0x3000 (8 KB)
 *  (No 33CK64MP106 / 64MC106 part exists in the XC16 v2.10 device set — see SKIP report.)
 *  REAL builds via scripts/build_xc_dspic33ck.sh blhex <PART>.
 *
 *  dsPIC33CK = single-core dsPIC33C: same FLAT NVM model as the dual-core dsPIC33CH
 *  (src/dspic) but at different SFR addresses + the NEW high-baud UART. The single-
 *  master dsPIC33CH64/128MP202 reuse src/dspic instead (built by build_xc_dspic.sh).
 *
 *  Addresses are in the bootloader's *byte* view of program flash (4 bytes per 24-bit
 *  instruction word). The bootloader occupies the low region (reset GOTO + IVT).
 */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H
#define BL_APP_BASE      0x00002000u   /* app region start (byte view)            */
#define BL_REGION_SIZE   0x00002000u   /* 8 KB reserved bootloader region (bytes) */
#define BL_LED_BIT       0u            /* PORTB bit for status LED (TODO: board)  */
#define BL_UART_FCY      100000000u    /* instruction clock Fcy (33CK max 100 MHz)*/
#define BL_UART_BAUD     57600u
#endif

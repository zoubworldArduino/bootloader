/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file config.h \brief PIC32MX250F128B (MIPS32 M4K) bootloader target config.
 *
 *  Small PIC32MX 1xx/2xx part — same M4K core, NVMCON flash and UART1 IP as the
 *  PIC32MX795F512L reference port (src/pic32mx); only flash/RAM size and pin count
 *  differ (USB 2.0 OTG, 28/44-pin). Flash: 128 KB program flash (KSEG0 program region origin
 *  0x9D000000, per the PIC32MX_DFP device .ld). SRAM: 32 KB.
 *
 *  Addresses below are in the bootloader's *virtual* KSEG0 view of program flash.
 *  The bootloader lives in low program flash; the application starts at BL_APP_BASE.
 *  XC32's device .ld (selected by -mprocessor) places the image (crt0 + MIPS reset
 *  vector in boot flash 0xBFC00000); these BL_* values document the BL/app split.
 *
 *  Clock: at reset the PIC32MX runs from the internal FRC oscillator (8 MHz);
 *  FNOSC=FRC, no PLL => SYSCLK = 8 MHz, PBCLK = SYSCLK (PBDIV=1). hal_clock_init()
 *  keeps this default, so PIC32_PBCLK = 8 MHz drives the UART baud divisor.
 */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H

#define BL_APP_BASE      0x9D004000u   /* app start in program flash (KVA)          */
#define BL_REGION_SIZE   0x00004000u   /* reserved bootloader region (bytes)        */

#define PIC32_PBCLK      8000000u      /* peripheral bus clock (FRC default)        */
#define BL_UART_BAUD     57600u        /* console baud                              */

#define BL_LED_PORT      B             /* PORTB (28/44-pin parts have no PORTD)      */
#define BL_LED_BIT       0u            /* RB0 (TODO: confirm per board)             */

#endif /* BL_CONFIG_H */

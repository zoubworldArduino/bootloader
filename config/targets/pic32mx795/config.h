/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file config.h \brief PIC32MX795F512L (MIPS32 M4K) bootloader target config.
 *
 *  Addresses are in the bootloader's *virtual* KSEG0 view of program flash
 *  (0x9D000000..0x9D07FFFF). The bootloader lives in the low program flash; the
 *  application starts at BL_APP_BASE. On a real HW build the placement of the BL in
 *  boot-flash (0xBFC00000, 12 KB) vs program-flash and the app region is finalised
 *  in the linker script; for this toolchain-verified build XC32's device .ld (crt0 +
 *  MIPS reset vector in boot flash) places the image and we keep the BL in low flash.
 *
 *  Clock assumption (documented): at reset the PIC32MX runs from the internal FRC
 *  oscillator (8 MHz); with FNOSC=FRC and no PLL, SYSCLK = 8 MHz and PBCLK = SYSCLK
 *  (PBDIV=1). hal_clock_init() leaves this default in place, so PIC32_PBCLK = 8 MHz
 *  drives the UART baud divisor. A production build would bring up the 80 MHz PLL.
 */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H

#define BL_APP_BASE      0x9D004000u   /* app start: 16 KB into program flash (KVA) */
#define BL_REGION_SIZE   0x00004000u   /* 16 KB reserved bootloader region (bytes)  */

#define PIC32_PBCLK      8000000u      /* peripheral bus clock (FRC default, see hdr) */
#define BL_UART_BAUD     57600u        /* console baud                              */

#define BL_LED_PORT_D    1             /* status LED on PORTD (Explorer16 RD0)      */
#define BL_LED_BIT       0u            /* RD0 (TODO: confirm per board)             */

#endif /* BL_CONFIG_H */

/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file config.h \brief PIC32MZ2064DAH169 (MIPS32 microAptiv/M-class, MZ-DA graphics)
 *  target config.
 *
 *  MZ-DA sibling of the PIC32MZ-EF port: identical program-flash geometry (2 MB at
 *  virtual KSEG0 base 0x9D000000, ROW 2 KB / PAGE 16 KB — DFP-confirmed,
 *  PIC32MZ-DA_DFP 1.6.239), identical NVMCON/NVMKEY flash controller and PPS UART1, so
 *  it reuses the src/pic32mz drivers and pic32mz_regs.h verbatim. The DA adds the
 *  Graphics/DDR subsystem (640 KB on-chip RAM @ 0x80000000) which the bootloader does
 *  not touch. Addresses below are in the bootloader's *virtual* KSEG0 view of program
 *  flash (0x9D000000..0x9D1FFFFF, 2 MB); the BL lives in low program flash, the app
 *  starts at BL_APP_BASE. XC32's device .ld (crt0 + MIPS reset vector in boot flash
 *  0xBFC00000) finalises placement.
 *
 *  Clock assumption (documented): at reset the PIC32MZ-DA runs from the internal FRC
 *  oscillator (8 MHz); SYSCLK = FRC and the UART peripheral bus (PBCLK2) = SYSCLK, so
 *  PIC32_PBCLK = 8 MHz drives the UART baud divisor. At 8 MHz the prefetch unit
 *  (PRECON) needs 0 flash wait states (reset default). A production build would bring
 *  up the 200 MHz SPLL and raise PRECON.PFMWS.
 */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H

#define BL_APP_BASE      0x9D004000u   /* app start: 16 KB into program flash (KVA) */
#define BL_REGION_SIZE   0x00004000u   /* 16 KB reserved bootloader region (bytes)  */

#define PIC32_PBCLK      8000000u      /* UART peripheral bus clock (FRC default)   */
#define BL_UART_BAUD     57600u        /* console baud                              */

/* PPS routing for UART1 (PIC32MZ-DA pins are remappable). PLACEHOLDER pin choices —
 * confirm against the target board. BL_U1RX_PPS_VAL selects the input pin feeding
 * U1RX; BL_U1TX_PPS_REG is the RPnnR output register of the TX pin, programmed with
 * the U1TX function code (1). */
#define BL_U1RX_PPS_VAL  0x02u         /* PLACEHOLDER: U1RXR input-pin select       */
#define BL_U1TX_PPS_REG  RPB2R         /* PLACEHOLDER: TX pin output-select register */
#define BL_U1TX_PPS_VAL  0x01u         /* U1TX peripheral output code (PIC32MZ PPS)  */

#define BL_LED_PORT_D    1             /* status LED on PORTD (PLACEHOLDER per board)*/
#define BL_LED_BIT       0u            /* RD0 (PLACEHOLDER: confirm per board)       */

#endif /* BL_CONFIG_H */

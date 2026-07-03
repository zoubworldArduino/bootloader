/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file config.h \brief PIC32MM0256GPM064 (MIPS32 microAptiv UC, microMIPS) target.
 *
 *  Addresses are in the bootloader's *virtual* KSEG0 view of program flash
 *  (0x9D000000..0x9D03FFFF, 256 KB). The bootloader lives in low program flash; the
 *  application starts at BL_APP_BASE. XC32's device .ld (crt0 + MIPS reset vector in
 *  boot flash 0xBFC00000) finalises placement for this toolchain-verified build.
 *
 *  Clock assumption (documented): at reset the PIC32MM runs from the internal FRC
 *  oscillator (8 MHz); SYSCLK = FRC and the UART peripheral bus = SYSCLK, so
 *  PIC32_PBCLK = 8 MHz drives the UART baud divisor (0 flash wait states at 8 MHz). A
 *  production build would bring up the SPLL and raise the flash wait states.
 */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H

#define BL_APP_BASE      0x9D004000u   /* app start: 16 KB into program flash (KVA) */
#define BL_REGION_SIZE   0x00004000u   /* 16 KB reserved bootloader region (bytes)  */

#define PIC32_PBCLK      8000000u      /* UART peripheral bus clock (FRC default)   */
#define BL_UART_BAUD     57600u        /* console baud                              */

/* PPS routing for UART1 (PIC32MM uses PIC24-style RPINRx/RPORx + RPCON lock).
 * PLACEHOLDER pin choices — confirm against the target board. BL_U1RX_PPS_REG is the
 * input-select register carrying the U1RXR field; BL_U1TX_PPS_REG is the RPORx output
 * register whose RPnR field takes the U1TX function code. */
#define BL_U1RX_PPS_REG  RPINR9        /* PLACEHOLDER: RPINR9 holds the U1RXR field  */
#define BL_U1RX_PPS_VAL  0x00000002u   /* PLACEHOLDER: U1RXR = input RPn pin code    */
#define BL_U1TX_PPS_REG  RPOR0         /* PLACEHOLDER: RPOR0 (RP1..RP4 output map)   */
#define BL_U1TX_PPS_VAL  0x00000001u   /* PLACEHOLDER: RP1R = U1TX function code     */

#define BL_LED_PORT_D    1             /* status LED on PORTB (PLACEHOLDER per board)*/
#define BL_LED_BIT       0u            /* RB0 (PLACEHOLDER: confirm per board)       */

#endif /* BL_CONFIG_H */

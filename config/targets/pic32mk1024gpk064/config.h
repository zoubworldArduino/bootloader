/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file config.h \brief PIC32MK1024GPK064 (MIPS32 microAptiv/M-class, MK-GP
 *  general-purpose) target config.
 *
 *  MK-GP sibling of the PIC32MK-MC (motor-control) port: identical program-flash
 *  geometry (1 MB at virtual KSEG0 base 0x9D000000, ROW 512 B / PAGE 4 KB —
 *  DFP-confirmed, PIC32MK-GP_DFP 1.9.258), identical NVMCON/NVMKEY flash controller
 *  and PPS UART1, so it reuses the src/pic32mk drivers and pic32mk_regs.h verbatim.
 *  The GP drops the motor-control PWM/SCM peripherals (irrelevant to the bootloader).
 *  Addresses below are in the bootloader's *virtual* KSEG0 view of program flash
 *  (0x9D000000..0x9D0FFFFF, 1 MB); the BL lives in low program flash, the app starts
 *  at BL_APP_BASE. XC32's device .ld (crt0 + MIPS reset vector in boot flash
 *  0xBFC00000) finalises placement.
 *
 *  Clock assumption (documented): at reset the PIC32MK runs from the internal FRC
 *  oscillator (8 MHz); SYSCLK = FRC and the UART peripheral bus (PBCLK) = SYSCLK, so
 *  PIC32_PBCLK = 8 MHz drives the UART baud divisor. At 8 MHz the prefetch unit
 *  (PRECON) needs 0 flash wait states (reset default). A production build would bring
 *  up the 120 MHz SPLL and raise PRECON.PFMWS.
 */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H

#define BL_APP_BASE      0x9D004000u   /* app start: 16 KB into program flash (KVA) */
#define BL_REGION_SIZE   0x00004000u   /* 16 KB reserved bootloader region (bytes)  */

#define PIC32_PBCLK      8000000u      /* UART peripheral bus clock (FRC default)   */
#define BL_UART_BAUD     57600u        /* console baud                              */

/* PPS routing for UART1 (PIC32MK pins are remappable). PLACEHOLDER pin choices —
 * confirm against the target board. BL_U1RX_PPS_VAL selects the input pin feeding
 * U1RX; BL_U1TX_PPS_REG is the RPnnR output register of the TX pin, programmed with
 * the U1TX function code (1). */
#define BL_U1RX_PPS_VAL  0x02u         /* PLACEHOLDER: U1RXR input-pin select       */
#define BL_U1TX_PPS_REG  RPC1R         /* PLACEHOLDER: TX pin output-select register */
#define BL_U1TX_PPS_VAL  0x01u         /* U1TX peripheral output code (PIC32MK PPS)  */

#define BL_LED_PORT_C    1             /* status LED on PORTC (PLACEHOLDER per board)*/
#define BL_LED_BIT       0u            /* RC0 (PLACEHOLDER: confirm per board)       */

#endif /* BL_CONFIG_H */

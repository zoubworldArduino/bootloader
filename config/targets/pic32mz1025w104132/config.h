/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file config.h \brief PIC32MZ1025W104132 (MIPS32 microAptiv/M-class, MZ-W "WFI32"
 *  Wi-Fi) target config.
 *
 *  ┌─ BUILD BLOCKED BY VENDOR DFP DEFECT ─────────────────────────────────────────┐
 *  │ This port does NOT build with the only available compiler (XC32 v5.10): the   │
 *  │ PIC32MZ-W_DFP 1.11.354 device headers (xc.h, xc-pic32m.h, proc/p32mz1025w...) │
 *  │ each have a malformed Apache-2.0 banner — a stray orphan " *" line immediately │
 *  │ AFTER the closing "*/". That stray '*' leaks to file scope and the compiler    │
 *  │ aborts at the first real declaration in <stdint.h>/musl (alltypes.h:7          │
 *  │ "typedef double _Double;": expected identifier or '(' before 'typedef').       │
 *  │ The PIC32MZ-EF/DA and PIC32MK DFPs have well-formed banners and build fine, so  │
 *  │ this is a defect in the W pack, not in this port. The scaffolding below + the   │
 *  │ regs header (pic32mz_w_regs.h) are correct and will build once Microchip ships  │
 *  │ a fixed PIC32MZ-W_DFP. Not wired into the orchestrator until then.             │
 *  └───────────────────────────────────────────────────────────────────────────────┘
 *
 *  MZ-W sibling of the PIC32MZ-EF port: identical NVMCON/NVMKEY flash controller and
 *  PPS UART1 (so it reuses the src/pic32mz drivers), but a DIFFERENT program-flash map
 *  (DFP-confirmed, PIC32MZ-W_DFP 1.11.354) — hence its own regs header
 *  pic32mz_w_regs.h:
 *    - program flash is 1 MB at virtual KSEG0 base 0x90000000 (physical 0x10000000),
 *      NOT the 0x9D000000 of the EF/DA parts;
 *    - self-program granularity is finer: ROW = 1 KB, PAGE = 4 KB.
 *  Addresses below are in the bootloader's *virtual* KSEG0 view of program flash
 *  (0x90000000..0x900FFFFF, 1 MB); the BL lives in low program flash, the app starts
 *  at BL_APP_BASE. XC32's device .ld (crt0 + MIPS reset vector in boot flash
 *  0xBFC00000) finalises placement.
 *
 *  Clock assumption (documented): at reset the PIC32MZ-W runs from the internal FRC
 *  oscillator (8 MHz); SYSCLK = FRC and the UART peripheral bus (PBCLK2) = SYSCLK, so
 *  PIC32_PBCLK = 8 MHz drives the UART baud divisor. At 8 MHz the prefetch unit
 *  (PRECON) needs 0 flash wait states (reset default). A production build would bring
 *  up the 200 MHz SPLL and raise PRECON.PFMWS.
 */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H

#define BL_APP_BASE      0x90004000u   /* app start: 16 KB into program flash (KVA) */
#define BL_REGION_SIZE   0x00004000u   /* 16 KB reserved bootloader region (bytes)  */

#define PIC32_PBCLK      8000000u      /* UART peripheral bus clock (FRC default)   */
#define BL_UART_BAUD     57600u        /* console baud                              */

/* PPS routing for UART1 (PIC32MZ-W pins are remappable). PLACEHOLDER pin choices —
 * confirm against the target board. BL_U1RX_PPS_VAL selects the input pin feeding
 * U1RX; BL_U1TX_PPS_REG is the RPnnR output register of the TX pin, programmed with
 * the U1TX function code (1). */
#define BL_U1RX_PPS_VAL  0x02u         /* PLACEHOLDER: U1RXR input-pin select       */
#define BL_U1TX_PPS_REG  RPB2R         /* PLACEHOLDER: TX pin output-select register */
#define BL_U1TX_PPS_VAL  0x01u         /* U1TX peripheral output code (PIC32MZ PPS)  */

#define BL_LED_PORT_D    1             /* status LED on PORTD (PLACEHOLDER per board)*/
#define BL_LED_BIT       0u            /* RD0 (PLACEHOLDER: confirm per board)       */

#endif /* BL_CONFIG_H */

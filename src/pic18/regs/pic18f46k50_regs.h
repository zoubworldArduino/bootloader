/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file pic18f46k50_regs.h
 * \brief Microchip PIC18F46K50 / PIC18F45K50 SFR definitions for the bootloader.
 *
 * When XC8 is available the build passes `-DBL_XC8` and this header defers to the
 * canonical `#include <xc.h>` (register-accurate, `-mcpu` selects the exact SFR set);
 * the real build targets the PIC18F45K50 (present in the local PIC18F-K DFP; the
 * 46K50 is not — same USB 8-bit family, identical table-engine/EECON NVM, EUSART and
 * I/O ports used here). Without XC8, the minimal hand placeholder below is used.
 *
 * Bit-mask constants and flash geometry are OUR OWN names (e.g. RCSTA_CREN), distinct
 * from XC8's `RCSTAbits`/`_RCSTA_CREN_MASK`, so they are defined in BOTH paths — the
 * drivers use `RCSTA &= ~RCSTA_CREN`, where `RCSTA` is either our address alias or the
 * xc.h SFR lvalue. Only the SFR *address* aliases live in the no-XC8 branch.
 *
 * PIC18 is an 8-bit Harvard core: program flash is reached through the table engine
 * (TBLPTR + TABLAT + TBLRD/TBLWT) plus the EECON1/EECON2 NVM controller — a different
 * self-program model from AVR/ARM.
 */
#ifndef PIC18F46K50_REGS_H
#define PIC18F46K50_REGS_H

#include <stdint.h>

/* --- Device flash geometry (always defined) -------------------------------- */
#define PIC18_FLASH_BASE        0x000000u      /* program-memory origin      */
#define PIC18_FLASH_SIZE        0x008000u      /* 32 KB program flash        */
#define PIC18_ERASE_ROW         64u            /* block (row) erase = 64 B   */
#define PIC18_WRITE_BLOCK       64u            /* write latch block = 64 B   */

/* Reset & interrupt vectors (PIC18 core, fixed). */
#define PIC18_VEC_RESET         0x0000u
#define PIC18_VEC_INT_HIGH      0x0008u
#define PIC18_VEC_INT_LOW       0x0018u

/* --- Bit-mask constants (our names; defined in both paths) ------------------ */
/* EECON1 */
#define EECON1_RD         (1u << 0)
#define EECON1_WR         (1u << 1)
#define EECON1_WREN       (1u << 2)
#define EECON1_WRERR      (1u << 3)
#define EECON1_FREE       (1u << 4)
#define EECON1_CFGS       (1u << 6)
#define EECON1_EEPGD      (1u << 7)
/* INTCON */
#define INTCON_GIE        (1u << 7)
/* TXSTA */
#define TXSTA_TXEN        (1u << 5)
#define TXSTA_SYNC        (1u << 4)
#define TXSTA_BRGH        (1u << 2)
#define TXSTA_TRMT        (1u << 1)
/* RCSTA */
#define RCSTA_SPEN        (1u << 7)
#define RCSTA_CREN        (1u << 4)
#define RCSTA_FERR        (1u << 2)
#define RCSTA_OERR        (1u << 1)
/* BAUDCON */
#define BAUDCON_BRG16     (1u << 3)
/* PIR1 */
#define PIR1_RCIF         (1u << 5)
#define PIR1_TXIF         (1u << 4)

#if defined(BL_XC8)
#  include <xc.h>
#else  /* ---- minimal placeholder (no XC8): SFR address aliases -------------- */

#define PIC18_SFR8(addr)   (*(volatile uint8_t *)(uintptr_t)(addr))

/* NVM / self-program controller. */
#define TBLPTRU           PIC18_SFR8(0xFF8u)
#define TBLPTRH           PIC18_SFR8(0xFF7u)
#define TBLPTRL           PIC18_SFR8(0xFF6u)
#define TABLAT            PIC18_SFR8(0xFF5u)
#define EECON1            PIC18_SFR8(0xFA6u)
#define EECON2            PIC18_SFR8(0xFA7u)
#define INTCON            PIC18_SFR8(0xFF2u)
/* EUSART1. */
#define RCSTA             PIC18_SFR8(0xFABu)
#define TXSTA             PIC18_SFR8(0xFACu)
#define BAUDCON           PIC18_SFR8(0xFB8u)
#define SPBRG             PIC18_SFR8(0xFAFu)
#define SPBRGH            PIC18_SFR8(0xFB0u)
#define TXREG             PIC18_SFR8(0xFADu)
#define RCREG             PIC18_SFR8(0xFAEu)
#define PIR1              PIC18_SFR8(0xF9Eu)
/* I/O ports (status LED + EUSART pins). */
#define TRISB             PIC18_SFR8(0xF93u)
#define LATB              PIC18_SFR8(0xF8Au)
#define PORTB             PIC18_SFR8(0xF81u)
#define TRISC             PIC18_SFR8(0xF94u)

#endif /* BL_XC8 */
#endif /* PIC18F46K50_REGS_H */

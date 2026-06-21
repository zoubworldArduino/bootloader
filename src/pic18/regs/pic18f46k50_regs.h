/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file pic18f46k50_regs.h
 * \brief MINIMAL, UNVERIFIED Microchip PIC18F46K50 SFR definitions for the bootloader.
 *
 * ⚠️ Placeholder: transcribed from the PIC18F46K50 datasheet (DS30000684, SFR map),
 * NOT compile-verified — Microchip's XC8 compiler is NOT installed on this machine,
 * so the canonical `#include <xc.h>` (which pulls the pic18f46k50 SFR + bit fields)
 * cannot be used. When XC8 is available, build with `-D__XC8` and this header steps
 * aside in favour of `<xc.h>` (see the guard below and README.md).
 *
 * PIC18 is an 8-bit Harvard core: SFRs live in the data-memory access bank near the
 * top of the address space (0xF00..0xFFF on PIC18F46K50). Program flash is NOT
 * memory-mapped into the data space; it is reached only through the table-pointer /
 * table-read-write engine (TBLPTR + TABLAT + TBLRD/TBLWT) plus the EECON1/EECON2
 * NVM controller. This is a fundamentally different self-program model from AVR/ARM.
 */
#ifndef PIC18F46K50_REGS_H
#define PIC18F46K50_REGS_H

#include <stdint.h>

/*
 * When building under XC8, defer entirely to the vendor device header.
 * XC8 maps SFRs through its own __at()/extern volatile machinery, so the manual
 * pointer definitions below would clash with it.
 */
#ifdef __XC8
#  include <xc.h>
#else  /* ---- minimal placeholder (no XC8) ------------------------------------- */

/*
 * SFRs are byte-wide and live at fixed data-memory addresses (PIC18F46K50 SFR map,
 * access bank). We model each as a volatile 8-bit lvalue at its absolute address.
 * Addresses below are from the PIC18F46K50 datasheet "Register File Summary".
 */
#define PIC18_SFR8(addr)   (*(volatile uint8_t *)(uintptr_t)(addr))

/* --- NVM / self-program controller (table writes + EECON) ------------------- */
/* Table pointer: 21-bit program address, split across three bytes. */
#define TBLPTRU            PIC18_SFR8(0xFF8u)   /* table pointer, upper byte  */
#define TBLPTRH           PIC18_SFR8(0xFF7u)   /* table pointer, high byte   */
#define TBLPTRL           PIC18_SFR8(0xFF6u)   /* table pointer, low byte    */
#define TABLAT            PIC18_SFR8(0xFF5u)   /* table latch (data in/out)  */

#define EECON1            PIC18_SFR8(0xFA6u)   /* NVM control register 1     */
#define EECON2            PIC18_SFR8(0xFA7u)   /* NVM unlock register (WO)   */

/* EECON1 bit masks (PIC18F46K50). */
#define EECON1_RD         (1u << 0)            /* read control               */
#define EECON1_WR         (1u << 1)            /* write/erase initiate       */
#define EECON1_WREN       (1u << 2)            /* write enable               */
#define EECON1_WRERR      (1u << 3)            /* write error flag           */
#define EECON1_FREE       (1u << 4)            /* row (block) erase enable   */
#define EECON1_CFGS       (1u << 6)            /* 1=config space, 0=flash/EE */
#define EECON1_EEPGD      (1u << 7)            /* 1=program flash, 0=EEPROM  */

/* --- Interrupt control (must clear GIE around the unlock sequence) ---------- */
#define INTCON            PIC18_SFR8(0xFF2u)
#define INTCON_GIE        (1u << 7)            /* global interrupt enable    */

/* --- EUSART1 (async serial transport) -------------------------------------- */
#define RCSTA             PIC18_SFR8(0xFABu)   /* receive status & control   */
#define TXSTA             PIC18_SFR8(0xFACu)   /* transmit status & control  */
#define BAUDCON           PIC18_SFR8(0xFB8u)   /* baud-rate control          */
#define SPBRG             PIC18_SFR8(0xFAFu)   /* baud-rate generator low    */
#define SPBRGH            PIC18_SFR8(0xFB0u)   /* baud-rate generator high   */
#define TXREG             PIC18_SFR8(0xFADu)   /* transmit register          */
#define RCREG             PIC18_SFR8(0xFAEu)   /* receive register           */
#define PIR1              PIC18_SFR8(0xF9Eu)   /* peripheral interrupt flag 1*/

/* TXSTA bits */
#define TXSTA_TXEN        (1u << 5)            /* transmit enable            */
#define TXSTA_SYNC        (1u << 4)            /* 0 = asynchronous mode      */
#define TXSTA_BRGH        (1u << 2)            /* high baud-rate select      */
#define TXSTA_TRMT        (1u << 1)            /* transmit shift reg empty   */
/* RCSTA bits */
#define RCSTA_SPEN        (1u << 7)            /* serial port enable         */
#define RCSTA_CREN        (1u << 4)            /* continuous receive enable  */
#define RCSTA_FERR        (1u << 2)            /* framing error              */
#define RCSTA_OERR        (1u << 1)            /* overrun error              */
/* BAUDCON bits */
#define BAUDCON_BRG16     (1u << 3)            /* 16-bit baud-rate generator */
/* PIR1 bits */
#define PIR1_RCIF         (1u << 5)            /* EUSART receive interrupt   */
#define PIR1_TXIF         (1u << 4)            /* EUSART transmit interrupt  */

/* --- PORTB/LATB/TRISB (status LED on RBx, board-dependent) ------------------ */
#define TRISB             PIC18_SFR8(0xF93u)   /* PORTB direction (1=input)  */
#define LATB              PIC18_SFR8(0xF8Au)   /* PORTB output latch         */
#define PORTB             PIC18_SFR8(0xF81u)   /* PORTB pins                 */
/* RC/TX pins live on PORTC (RC6=TX, RC7=RX); direction set by the EUSART. */
#define TRISC             PIC18_SFR8(0xF94u)   /* PORTC direction            */

/* --- Device flash geometry (PIC18F46K50: 32 KB program flash) -------------- */
#define PIC18_FLASH_BASE        0x000000u      /* program-memory origin      */
#define PIC18_FLASH_SIZE        0x008000u      /* 32 KB program flash        */
#define PIC18_ERASE_ROW         64u            /* block (row) erase = 64 B   */
#define PIC18_WRITE_BLOCK       64u            /* write latch block = 64 B   */

/* Reset & interrupt vectors (PIC18 core, fixed). */
#define PIC18_VEC_RESET         0x0000u
#define PIC18_VEC_INT_HIGH      0x0008u
#define PIC18_VEC_INT_LOW       0x0018u

#endif /* __XC8 */
#endif /* PIC18F46K50_REGS_H */

/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file pic18_modern_regs.h
 * \brief Microchip "modern NVM-controller" PIC18 families — K40 / K42 / Q10 / Q43.
 *        Covers PIC18F{24,25,26,27}{K40,K42,Q10,Q43} (the LF siblings too).
 *
 * Unlike the classic PIC18F45/46K50 (table engine + EECON1/EECON2, see
 * pic18f46k50_regs.h), these families self-program through an NVMCON controller.
 * The controller is NOT the same across the four series — there are THREE distinct
 * flash engines and TWO distinct async-serial peripherals, selected here per part
 * from the real DFP register sets (PIC18F-K_DFP 1.15.303, PIC18F-Q_DFP 1.28.451):
 *
 *   series | flash engine                         | async serial
 *   -------+--------------------------------------+----------------------------
 *   K40    | TBL latches + NVMCON1{NVMREG}/NVMCON2 | legacy EUSART1 + PPS
 *   K42    | TBL latches + NVMCON1{NVMREG}/NVMCON2 | new "UART" U1 + PPS
 *   Q10    | NVMADR/NVMDAT + NVMCON0/1/2 (SEC*)    | legacy EUSART1 + PPS
 *   Q43    | NVMADR/NVMDAT + NVMCON1.NVMCMD/NVMLOCK| new "UART" U1 + PPS
 *
 * The engine is exposed to the drivers as exactly ONE of:
 *   PIC18_NVM_TBL      — table-write latches, NVMCON1 with the 2-bit NVMREG select
 *                        (NVMREG=0b10 -> program-flash-memory), NVMCON2 0x55/0xAA.
 *   PIC18_NVM_NVMCON0  — word write via NVMADR(22b)/NVMDAT(16b), NVMCON0.NVMEN,
 *                        NVMCON1 RD/WR/SECWR/SECER, NVMCON2 0x55/0xAA unlock.
 *   PIC18_NVM_NVMCMD   — command engine: NVMADR/NVMDAT, NVMCON1.NVMCMD<2:0>,
 *                        NVMLOCK 0x55/0xAA, NVMCON0.GO (self-clearing).
 * and the serial as ONE of:
 *   PIC18_UART_EUSART_PPS — RC1STA/TX1STA/SP1BRGL:H/BAUD1CON, PIR3, RX1PPS/RC6PPS.
 *   PIC18_UART_U1         — U1CON0/1, U1BRGL:H, U1TXB/U1RXB, U1FIFO, U1RXPPS/RC6PPS.
 *
 * REAL vs PLACEHOLDER: every SFR/bit *name* and the flash *geometry* (sizes), the
 * EUSART/UART register naming and the RX PPS input code (RC7 = 0x17) come straight
 * from the DFP .PIC/<xc.h>. The flash erase/write *sequences*, the PPS *output*
 * source codes (the EDC does not carry them — datasheet PPS-output tables) and the
 * 64-MHz HFINTOSC OSCFRQ code are datasheet-derived and HARDWARE-UNVERIFIED (no
 * board here), exactly like the rest of this src/pic18 port (see README.md).
 */
#ifndef PIC18_MODERN_REGS_H
#define PIC18_MODERN_REGS_H

#include <stdint.h>

/* --- Common PIC18 core constants (always defined) --------------------------- */
#define PIC18_FLASH_BASE        0x000000u      /* program-memory origin (bytes) */
#define PIC18_VEC_RESET         0x0000u
#define PIC18_VEC_INT_HIGH      0x0008u
#define PIC18_VEC_INT_LOW       0x0018u

/* =================== per-part: engine + serial + flash size ================== */
#if   defined(__PIC18F24K40__) || defined(__PIC18LF24K40__) || \
      defined(__PIC18F25K40__) || defined(__PIC18LF25K40__) || \
      defined(__PIC18F26K40__) || defined(__PIC18LF26K40__) || \
      defined(__PIC18F27K40__) || defined(__PIC18LF27K40__) || \
      defined(__PIC18F65K40__) || defined(__PIC18F66K40__) || defined(__PIC18F67K40__)
#  define PIC18_NVM_TBL
#  define PIC18_UART_EUSART_PPS
#  define PIC18_ERASE_ROW       64u            /* K40 erase block  = 64 B   */
#  define PIC18_WRITE_BLOCK     64u            /* K40 write latches= 64 B   */
#  define PIC18_UART_TXPPS_SRC  0x09u          /* RC6PPS <- TX1/CK1 (datasheet PPS-out) */
#  if defined(__PIC18F65K40__) || defined(__PIC18F66K40__) || defined(__PIC18F67K40__)
/* The 64-pin K40 parts have no ANSELC SFR — PORTC (incl. RC6/RC7) is digital-only,
 * so the EUSART init must not try to clear an analog-select bit there (.PIC: no
 * ANSELC on 65/66/67K40, present on the 28/40-pin 24-27K40). */
#    define PIC18_UART_NO_ANSELC
#  endif

#elif defined(__PIC18F24K42__) || defined(__PIC18LF24K42__) || \
      defined(__PIC18F25K42__) || defined(__PIC18LF25K42__) || \
      defined(__PIC18F26K42__) || defined(__PIC18LF26K42__) || \
      defined(__PIC18F27K42__) || defined(__PIC18LF27K42__)
#  define PIC18_NVM_TBL
#  define PIC18_UART_U1
#  define PIC18_GIE_REG         INTCON0         /* K42 has vectored IRQs: GIE is in INTCON0 */
#  define PIC18_ERASE_ROW       128u           /* K42 erase page   = 128 B  */
#  define PIC18_WRITE_BLOCK     128u           /* K42 write latches= 128 B  */
#  define PIC18_UART_TXPPS_SRC  0x13u          /* RC6PPS <- U1TX (datasheet PPS-out) */

#elif defined(__PIC18F24Q10__) || defined(__PIC18LF24Q10__) || \
      defined(__PIC18F25Q10__) || defined(__PIC18LF25Q10__) || \
      defined(__PIC18F26Q10__) || defined(__PIC18LF26Q10__) || \
      defined(__PIC18F27Q10__) || defined(__PIC18LF27Q10__)
#  define PIC18_NVM_NVMCON0
#  define PIC18_UART_EUSART_PPS
#  define PIC18_ERASE_ROW       128u           /* Q10 erase page   = 128 B  */
#  define PIC18_WRITE_BLOCK     128u           /* word-write loop within page */
#  define PIC18_UART_TXPPS_SRC  0x09u          /* RC6PPS <- TX1/CK1 (datasheet PPS-out) */

#elif defined(__PIC18F25Q43__) || defined(__PIC18LF25Q43__) || \
      defined(__PIC18F26Q43__) || defined(__PIC18LF26Q43__) || \
      defined(__PIC18F27Q43__) || defined(__PIC18LF27Q43__)
#  define PIC18_NVM_NVMCMD
#  define PIC18_UART_U1
#  define PIC18_ERASE_ROW       256u           /* Q43 erase page = 128 words = 256 B */
#  define PIC18_WRITE_BLOCK     256u           /* word-write loop within page */
#  define PIC18_UART_TXPPS_SRC  0x13u          /* RC6PPS <- U1TX (datasheet PPS-out) */

/* ===== High-pin CLASSIC-EECON families (NOT modern: no OSCFRQ / NVMCON / PPS) =====
 * K22 / K80 / K90 (64/80-pin): same EECON1/EECON2 table engine as 45/46K50 — so NO
 * engine flag here (driver falls to PIC18_NVM_CLASSIC). Their async serial is a
 * fixed-pin EUSART1 (TX=RC6, RX=RC7) whose SFRs carry the trailing "1" suffix
 * (RCSTA1/TXSTA1/BAUDCON1/SPBRG1/SPBRGH1/TXREG1/RCREG1) and whose RC1IF/TX1IF sit in
 * PIR1 bit5/bit4 — verified from the PIC18F-K_DFP .PIC. 64 B erase + 64 B write. */
#elif defined(__PIC18F65K22__) || defined(__PIC18F66K22__) || defined(__PIC18F67K22__) || \
      defined(__PIC18F65K80__) || defined(__PIC18F66K80__) || \
      defined(__PIC18F65K90__) || defined(__PIC18F66K90__) || defined(__PIC18F67K90__)
#  define PIC18_UART_EUSART1
#  define PIC18_UART_HAS_BAUDCON
#  define PIC18_ERASE_ROW       64u
#  define PIC18_WRITE_BLOCK     64u
#  if   defined(__PIC18F65K22__) || defined(__PIC18F65K80__) || defined(__PIC18F65K90__)
#    define PIC18_FLASH_SIZE    0x008000u      /* 32 KB */
#  elif defined(__PIC18F66K22__) || defined(__PIC18F66K80__) || defined(__PIC18F66K90__)
#    define PIC18_FLASH_SIZE    0x010000u      /* 64 KB */
#  else
#    define PIC18_FLASH_SIZE    0x020000u      /* 128 KB (67K22/67K90) */
#  endif

/* ===== J-series (PIC18F-J_DFP): self-write flash, NO data EEPROM =====
 * EECON1 has WR/WREN/WRERR/FREE but NO EEPGD/CFGS (all memory is program flash), so
 * the classic setup masks don't apply -> distinct engine flag PIC18_NVM_J. Erase
 * block = 1024 B, write latches = 64 B (.PIC ProgrammingRowSize). The Flash
 * Configuration Words live in the top words of program flash (CodeSector ends at
 * 0x..F8); the bootloader at the bottom never touches them. Fixed-pin suffix-1
 * EUSART1, 16-bit BRG. */
#elif defined(__PIC18F65J10__) || defined(__PIC18F66J10__) || defined(__PIC18F67J10__) || \
      defined(__PIC18F65J50__) || defined(__PIC18F66J50__) || defined(__PIC18F67J50__)
#  define PIC18_NVM_J
#  define PIC18_UART_EUSART1
#  define PIC18_UART_HAS_BAUDCON
#  define PIC18_ERASE_ROW       1024u
#  define PIC18_WRITE_BLOCK     64u
#  if   defined(__PIC18F65J10__) || defined(__PIC18F65J50__)
#    define PIC18_FLASH_SIZE    0x008000u      /* 32 KB */
#  elif defined(__PIC18F66J10__) || defined(__PIC18F66J50__)
#    define PIC18_FLASH_SIZE    0x010000u      /* 64 KB */
#  else
#    define PIC18_FLASH_SIZE    0x020000u      /* 128 KB */
#  endif

/* ===== Legacy 64/80-pin (PIC18Fxxxx_DFP): full classic EECON =====
 * EECON1 = RD/WR/WREN/WRERR/FREE/CFGS/EEPGD (same engine as 45/46K50, with data
 * EEPROM) -> PIC18_NVM_CLASSIC. 64 B erase. Two EUSART1 flavours, both suffix-1,
 * fixed-pin: enhanced (BAUDCON1 + SPBRGH1, 16-bit BRG) on 6525/6621/6622/6722,
 * original (no BAUDCON, 8-bit SPBRG1 only, BRGH) on 6520/6620/6720/8520/8620/8720.
 * Write-latch size: 64 B on 6622/6722, 8 B on the rest (.PIC ProgrammingRowSize). */
#elif defined(__PIC18F6622__) || defined(__PIC18F6722__)
#  define PIC18_UART_EUSART1
#  define PIC18_UART_HAS_BAUDCON
#  define PIC18_ERASE_ROW       64u
#  define PIC18_WRITE_BLOCK     64u
#  if defined(__PIC18F6622__)
#    define PIC18_FLASH_SIZE    0x010000u      /* 64 KB */
#  else
#    define PIC18_FLASH_SIZE    0x020000u      /* 128 KB */
#  endif
#elif defined(__PIC18F6525__) || defined(__PIC18F6621__)
#  define PIC18_UART_EUSART1
#  define PIC18_UART_HAS_BAUDCON
#  define PIC18_ERASE_ROW       64u
#  define PIC18_WRITE_BLOCK     8u
#  if defined(__PIC18F6525__)
#    define PIC18_FLASH_SIZE    0x00C000u      /* 48 KB */
#  else
#    define PIC18_FLASH_SIZE    0x010000u      /* 64 KB */
#  endif
#elif defined(__PIC18F6520__) || defined(__PIC18F6620__) || defined(__PIC18F6720__) || \
      defined(__PIC18F8520__) || defined(__PIC18F8620__) || defined(__PIC18F8720__)
#  define PIC18_UART_EUSART1                    /* no BAUDCON -> 8-bit SPBRG1, BRGH */
#  define PIC18_ERASE_ROW       64u
#  define PIC18_WRITE_BLOCK     8u
#  if   defined(__PIC18F6520__) || defined(__PIC18F8520__)
#    define PIC18_FLASH_SIZE    0x008000u      /* 32 KB */
#  elif defined(__PIC18F6620__) || defined(__PIC18F8620__)
#    define PIC18_FLASH_SIZE    0x010000u      /* 64 KB */
#  else
#    define PIC18_FLASH_SIZE    0x020000u      /* 128 KB (6720/8720) */
#  endif

#else
#  error "pic18_modern_regs.h: unknown part (define -D__PIC18F26K40__ / ..K42 / ..Q10 / ..Q43 / ..K22 / ..K80 / ..K90 / ..J10 / ..J50 / legacy 65xx/8xxx)"
#endif

/* Program-flash size from the part number's 2nd-3rd digits (24/25/26/27).
 * The high-pin K22/K80/K90/K40, the J-series and the legacy 65xx/8xxx parts set
 * PIC18_FLASH_SIZE inside their own engine block above, so skip this chain for them. */
#ifndef PIC18_FLASH_SIZE
#if   defined(__PIC18F24K40__)||defined(__PIC18LF24K40__)||defined(__PIC18F24K42__)||defined(__PIC18LF24K42__)|| \
      defined(__PIC18F24Q10__)||defined(__PIC18LF24Q10__)
#  define PIC18_FLASH_SIZE      0x004000u      /* 16 KB */
#elif defined(__PIC18F25K40__)||defined(__PIC18LF25K40__)||defined(__PIC18F25K42__)||defined(__PIC18LF25K42__)|| \
      defined(__PIC18F25Q10__)||defined(__PIC18LF25Q10__)||defined(__PIC18F25Q43__)||defined(__PIC18LF25Q43__)|| \
      defined(__PIC18F65K40__)
#  define PIC18_FLASH_SIZE      0x008000u      /* 32 KB */
#elif defined(__PIC18F26K40__)||defined(__PIC18LF26K40__)||defined(__PIC18F26K42__)||defined(__PIC18LF26K42__)|| \
      defined(__PIC18F26Q10__)||defined(__PIC18LF26Q10__)||defined(__PIC18F26Q43__)||defined(__PIC18LF26Q43__)|| \
      defined(__PIC18F66K40__)
#  define PIC18_FLASH_SIZE      0x010000u      /* 64 KB */
#elif defined(__PIC18F27K40__)||defined(__PIC18LF27K40__)||defined(__PIC18F27K42__)||defined(__PIC18LF27K42__)|| \
      defined(__PIC18F27Q10__)||defined(__PIC18LF27Q10__)||defined(__PIC18F27Q43__)||defined(__PIC18LF27Q43__)|| \
      defined(__PIC18F67K40__)
#  define PIC18_FLASH_SIZE      0x020000u      /* 128 KB */
#else
#  error "pic18_modern_regs.h: cannot determine flash size for this part"
#endif
#endif /* PIC18_FLASH_SIZE */

/* --- Bit-mask constants (our names; standard across the modern PIC18 NVM) ---- */
/* TBL engine NVMCON1 (K40/K42): same bit layout as classic EECON1 + 2-bit NVMREG. */
#define NVMCON1_RD        (1u << 0)
#define NVMCON1_WR        (1u << 1)
#define NVMCON1_WREN      (1u << 2)
#define NVMCON1_WRERR     (1u << 3)
#define NVMCON1_FREE      (1u << 4)
#define NVMCON1_NVMREG_PFM (2u << 6)   /* NVMREG<1:0> = 0b10 -> program flash memory */

/* NVMCON0 engine (Q10): NVMCON0.NVMEN/NVMERR + NVMCON1 RD/SECRD/WR/SECWR/SECER. */
#define NVMCON0_NVMEN     (1u << 7)
#define NVMCON0_NVMERR    (1u << 4)
#define NVMCON1_Q_RD      (1u << 0)
#define NVMCON1_Q_SECRD   (1u << 1)
#define NVMCON1_Q_WR      (1u << 4)
#define NVMCON1_Q_SECWR   (1u << 5)
#define NVMCON1_Q_SECER   (1u << 6)

/* NVMCMD engine (Q43): NVMCON1.NVMCMD<2:0> command, NVMCON0.GO start, NVMLOCK. */
#define NVMCON0_GO        (1u << 0)
#define NVMCON1_WRERRX    (1u << 7)    /* NVMCON1.WRERR on the command engine */
#define PIC18_NVMCMD_READ        0x00u /* word read at NVMADR (datasheet Tbl 13-2) */
#define PIC18_NVMCMD_READ_POST   0x02u /* word read + post-increment NVMADR */
#define PIC18_NVMCMD_WRITE_WORD  0x03u /* write one word at NVMADR */
#define PIC18_NVMCMD_WRITE_PAGE  0x05u /* program page buffer -> PFM */
#define PIC18_NVMCMD_ERASE_PAGE  0x06u /* erase the page containing NVMADR */

/* INTCON: on the modern PIC18, global IRQ enable moved to INTCON0.GIE (bit7) when
 * vectored interrupts are used; the legacy INTCON.GIE (bit7) is retained otherwise.
 * The bootloader keeps IRQs disabled, so we only ever clear the high bit. */
#define INTCON_GIE        (1u << 7)

/* Legacy EUSART bit masks (K40/Q10). */
#define TXSTA_TXEN        (1u << 5)
#define TXSTA_BRGH        (1u << 2)
#define TXSTA_TRMT        (1u << 1)
#define RCSTA_SPEN        (1u << 7)
#define RCSTA_CREN        (1u << 4)
#define RCSTA_OERR        (1u << 1)
#define BAUDCON_BRG16     (1u << 3)
/* PIR3 flags for EUSART1 (identical on K40 and Q10). */
#define PIC18_E_RCIF      (1u << 5)    /* PIR3.RC1IF */
#define PIC18_E_TXIF      (1u << 4)    /* PIR3.TX1IF */

/* Classic EECON1 table engine — K22/K80/K90, J-series and legacy 65xx/8xxx route
 * through this header but use EECON1/EECON2 (not NVMCON). EEPGD/CFGS are absent on the
 * J-series (all program flash, no data EEPROM); the J path uses only WREN/WR/FREE. */
#define EECON1_RD         (1u << 0)
#define EECON1_WR         (1u << 1)
#define EECON1_WREN       (1u << 2)
#define EECON1_WRERR      (1u << 3)
#define EECON1_FREE       (1u << 4)
#define EECON1_CFGS       (1u << 6)
#define EECON1_EEPGD      (1u << 7)
/* Fixed-pin suffix-1 EUSART1 (K22/K80/K90, J, legacy): RC1IF/TX1IF live in PIR1
 * bit5/bit4 — verified from the .PIC PIR1 field layout. */
#define PIR1_TXIF         (1u << 4)
#define PIR1_RCIF         (1u << 5)

/* New UART (U1) bit masks (K42/Q43). */
#define U1CON0_BRGS       (1u << 7)    /* high-speed baud (Fosc/4) */
#define U1CON0_TXEN       (1u << 5)
#define U1CON0_RXEN       (1u << 4)
/* U1CON0.MODE<3:0> = 0b0000 -> 8-bit async, no parity. */
#define U1CON1_ON         (1u << 7)
#define U1FIFO_RXBE       (1u << 1)    /* RX buffer empty (no byte available) */
#define U1FIFO_TXBE       (1u << 5)    /* TX buffer empty (room to write)     */
#define U1ERRIR_RXFOIF    (1u << 3)    /* RX FIFO overflow */

/* RX PPS *input* code RC7 = portC(2)<<3 | pin7 = 0b010111 (DFP VirtualPin ppsval). */
#define PIC18_UART_RXPPS_RC7   0x17u

/* Marks the genuinely-modern families (K40/K42/Q10/Q43) for the HAL: only these carry
 * the OSCFRQ/OSCCON1 oscillator SFRs, so hal_clock_init writes the 64-MHz HFINTOSC
 * selector to match BL_UART_FOSC. The high-pin CLASSIC-EECON parts (K22/K80/K90), the
 * J-series and the legacy 65xx/8xxx parts have NO OSCFRQ (clock from CONFIG words) and
 * must NOT define PIC18_MODERN, or hal_clock_init would touch absent registers. The
 * OSCFRQ code is datasheet-derived, HARDWARE-UNVERIFIED. */
#if defined(PIC18_NVM_TBL) || defined(PIC18_NVM_NVMCON0) || defined(PIC18_NVM_NVMCMD)
#  define PIC18_MODERN
#  define PIC18_OSCFRQ_64MHZ   0x08u
#endif

#if defined(BL_XC8)
#  include <xc.h>
#else
#  error "modern PIC18 (K40/K42/Q10/Q43) is XC8-only: build with -DBL_XC8 (XC8 is installed)"
#endif

#endif /* PIC18_MODERN_REGS_H */

/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file pic32mm_regs.h
 * \brief Microchip PIC32MM (MIPS32 microAptiv UC, microMIPS-only) device-header shim
 *        + flash geometry. Like the PIC32MX/MZ ports the SFRs come straight from the
 *        canonical Microchip device header `<xc.h>` (provided by XC32 + the
 *        PIC32MM-GPM/GPL DFP); this header only adds the flash-geometry constants the
 *        HAL and NVM driver need so mcu.h has a single thing to include.
 *
 * The MIPS32 memory model (KSEG0 cached / KSEG1 uncached aliasing one physical map)
 * and the NVMCON/NVMKEY self-program controller are IDENTICAL to PIC32MX/MZ — the
 * PIC32MM deltas are only: a microMIPS-only core (the ISA is selected by the XC32
 * -mprocessor=32MM... target, transparent to C), a smaller program flash (≤256 KB at
 * virtual KSEG0 0x9D000000) and a finer self-program geometry: ROW = 256 bytes,
 * PAGE = 2048 bytes (DFP ATDF-confirmed: ROW_SIZE=256, PAGE_SIZE=2048). The UART1 and
 * PPS register layout match MX/MZ, so the drivers are reused byte-for-byte with this
 * geometry pulled from here.
 */
#ifndef PIC32MM_REGS_H
#define PIC32MM_REGS_H

#include <xc.h>      /* canonical SFR map for -mprocessor=32MM... (NVMCON, NVMKEY,
                      * NVMADDR, NVMDATA, NVMSRCADDR, U1*, PPS, TRISx/LATx) */
#include <stdint.h>

/* KSEG0/KSEG1 virtual→physical translation (fixed-mapping segments). */
#define PIC32_KVA_TO_PA(v)   ((uint32_t)(v) & 0x1FFFFFFFu)
#define PIC32_PA_TO_KVA0(p)  ((uint32_t)(p) | 0x80000000u)   /* cached   KSEG0 */
#define PIC32_PA_TO_KVA1(p)  ((uint32_t)(p) | 0xA0000000u)   /* uncached KSEG1 */

/* ---- Program-flash geometry (PIC32MM0256GPM064, DFP ATDF-confirmed) ----------
 * 256 KB program flash, virtual KSEG0 base 0x9D000000 (physical 0x1D000000).
 * Self-program granularity: ROW = 256 bytes (64 words), PAGE = 2048 bytes.       */
#define PIC32_FLASH_BASE_KVA  0x9D000000u   /* cached program-flash base       */
#define PIC32_FLASH_BASE_PA   0x1D000000u   /* physical program-flash base     */
#define PIC32_FLASH_SIZE      0x00040000u   /* 256 KB program flash            */
#define PIC32_FLASH_ROW_BYTES 256u          /* NVM row-program granularity     */
#define PIC32_FLASH_PAGE_BYTES 2048u        /* NVM page-erase granularity      */

/* ---- NVMCON operation selectors (NVMCON.NVMOP[3:0]) ------------------------- */
#define PIC32_NVMOP_NOP        0x0u         /* no operation                    */
#define PIC32_NVMOP_WRWORD     0x1u         /* word program                    */
#define PIC32_NVMOP_WRROW      0x3u         /* row program (from NVMSRCADDR)   */
#define PIC32_NVMOP_ERPAGE     0x4u         /* page erase                      */

/* ---- NVMCON control/status bits -------------------------------------------- */
#define PIC32_NVMCON_NVMOP_MASK 0x0000000Fu
#define PIC32_NVMCON_WR         (1u << 15)  /* start/poll the program-erase    */
#define PIC32_NVMCON_WREN       (1u << 14)  /* write enable                    */
#define PIC32_NVMCON_WRERR      (1u << 13)  /* write error (sticky)            */
#define PIC32_NVMCON_LVDERR     (1u << 12)  /* low-voltage detect error        */

/* Unlock keys for the NVMKEY register (datasheet sequence). */
#define PIC32_NVMKEY1           0xAA996655u
#define PIC32_NVMKEY2           0x556699AAu

/* ---- UART1 status/mode bits (the SFRs themselves come from <xc.h>) ---------- */
#define PIC32_U1MODE_ON         (1u << 15)  /* UART enable                     */
#define PIC32_U1MODE_BRGH       (1u << 3)   /* high-speed (÷4) baud            */
#define PIC32_U1STA_UTXEN       (1u << 10)  /* transmit enable                 */
#define PIC32_U1STA_URXEN       (1u << 12)  /* receive enable                  */
#define PIC32_U1STA_URXDA       (1u << 0)   /* receive data available          */
#define PIC32_U1STA_UTXBF       (1u << 9)   /* transmit buffer full            */
#define PIC32_U1STA_TRMT        (1u << 8)   /* transmit shift register empty   */

#endif /* PIC32MM_REGS_H */

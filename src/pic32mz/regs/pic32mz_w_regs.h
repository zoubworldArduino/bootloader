/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file pic32mz_w_regs.h
 * \brief Microchip PIC32MZ1025W104132 (MIPS32 microAptiv / M-class, Wi-Fi "WFI32"
 *        sub-family) device-header shim + flash geometry. Sibling of the PIC32MZ-EF
 *        port (src/pic32mz): the NVMCON/NVMKEY flash controller, the unlock sequence
 *        and the PPS-remappable UART1 register layout are identical, so this port
 *        reuses the existing src/pic32mz drivers (nvm/uart/gpio) verbatim. Only the
 *        program-flash *geometry* differs, which is why the MZ-W gets its own regs
 *        header rather than sharing pic32mz_regs.h.
 *
 * MZ-W vs MZ-EF flash-map deltas (DFP/ATDF-confirmed, PIC32MZ-W_DFP 1.11.354):
 *  - program flash is 1 MB (not 2 MB) and lives at virtual KSEG0 base 0x90000000
 *    (physical 0x10000000) — NOT the 0x9D000000/0x1D000000 of the EF/DA parts.
 *  - self-program granularity is finer: ROW = 1024 B (256 words), PAGE = 4096 B.
 *  The boot-flash reset vector at 0xBFC00000 and the KVA→PA fixed-segment masking are
 *  unchanged. The SFRs themselves still come from the canonical <xc.h>.
 */
#ifndef PIC32MZ_W_REGS_H
#define PIC32MZ_W_REGS_H

#include <xc.h>      /* canonical SFR map for -mprocessor=32MZ1025W104132 (NVMCON,
                      * NVMKEY, NVMADDR, NVMDATA, NVMSRCADDR, U1*, PPS, TRISx/LATx) */
#include <stdint.h>

/* KSEG0/KSEG1 virtual→physical translation (fixed-mapping segments). */
#define PIC32_KVA_TO_PA(v)   ((uint32_t)(v) & 0x1FFFFFFFu)
#define PIC32_PA_TO_KVA0(p)  ((uint32_t)(p) | 0x80000000u)   /* cached   KSEG0 */
#define PIC32_PA_TO_KVA1(p)  ((uint32_t)(p) | 0xA0000000u)   /* uncached KSEG1 */

/* ---- Program-flash geometry (PIC32MZ1025W104132, DFP ATDF-confirmed) ---------
 * 1 MB program flash, virtual KSEG0 base 0x90000000 (physical 0x10000000).
 * Self-program granularity: ROW = 1024 bytes (256 words), PAGE = 4096 bytes.    */
#define PIC32_FLASH_BASE_KVA  0x90000000u   /* cached program-flash base       */
#define PIC32_FLASH_BASE_PA   0x10000000u   /* physical program-flash base     */
#define PIC32_FLASH_SIZE      0x00100000u   /* 1 MB program flash              */
#define PIC32_FLASH_ROW_BYTES 1024u         /* NVM row-program granularity     */
#define PIC32_FLASH_PAGE_BYTES 4096u        /* NVM page-erase granularity      */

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

#endif /* PIC32MZ_W_REGS_H */

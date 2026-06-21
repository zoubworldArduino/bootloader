/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file ra4m1_regs.h
 * \brief MINIMAL, hand-written Renesas RA4M1 (R7FA4M1AB, Cortex-M4F) register
 *        definitions for the bootloader. This is the MCU of the Arduino UNO R4
 *        (Minima/WiFi). The official Renesas FSP / device header was NOT present on
 *        the build machine, so only the peripherals the bootloader needs are defined
 *        here: SYSTEM (module-stop / clock), FACI/FCU (code-flash self-program),
 *        SCI2 (UART, polled), PFS (port function select) and PORT1 (LED). Addresses
 *        and bit encodings are from the Renesas RA4M1 Group User's Manual (R01UH0887).
 *        Build is toolchain-verified (arm-none-eabi-gcc, -mcpu=cortex-m4); replace
 *        with the official Renesas header when available. Renesas = new ARM vendor
 *        (9th: after Atmel/Microchip, ST, NXP, Raspberry Pi, Nordic, Silicon Labs,
 *        Texas Instruments).
 *
 * The R7FA4M1AB maps 256 KB code flash at 0x00000000 (CPU executes in place) and
 * 32 KB SRAM at 0x20000000. (An 8 KB data flash at 0x40100000 is NOT used.) The
 * bootloader is polled, no IRQs are used. Reset clock = MOCO, the 8 MHz internal
 * middle-speed on-chip oscillator.
 */
#ifndef RA4M1_REGS_H
#define RA4M1_REGS_H

#include <stdint.h>

/* ----- CMSIS core (Cortex-M4F, ARMv7E-M, VTOR + FPU present) ---------------- */
typedef enum IRQn {
    /* Cortex-M4 processor exceptions */
    NonMaskableInt_IRQn   = -14,
    HardFault_IRQn        = -13,
    MemoryManagement_IRQn = -12,
    BusFault_IRQn         = -11,
    UsageFault_IRQn       = -10,
    SVCall_IRQn           = -5,
    DebugMonitor_IRQn     = -4,
    PendSV_IRQn           = -2,
    SysTick_IRQn          = -1,
    /* RA4M1 peripheral IRQs are routed through the ICU event-link table; the
     * bootloader is polled and uses none of them. */
} IRQn_Type;

#define __CM4_REV              1
#define __MPU_PRESENT          1   /* RA4M1 M4 has an MPU                       */
#define __VTOR_PRESENT         1   /* RA4M1 M4 has VTOR                         */
#define __FPU_PRESENT          1   /* Cortex-M4F single-precision FPU           */
#define __NVIC_PRIO_BITS       4   /* RA4M1: 4 priority bits                    */
#define __Vendor_SysTickConfig 0

#include <core_cm4.h>

#define REG32(a) (*(volatile uint32_t *)(uintptr_t)(a))
#define REG16(a) (*(volatile uint16_t *)(uintptr_t)(a))
#define REG8(a)  (*(volatile uint8_t  *)(uintptr_t)(a))

/* ----- Memory map bases (RA4M1 User's Manual, Address Space) --------------- */
#define RA4M1_FLASH_BASE       0x00000000u   /* 256 KB code flash, XIP          */
#define RA4M1_RAM_BASE         0x20000000u   /* 32 KB SRAM                      */

/* ----- System / clock / module-stop (SYSC + MSTP) -------------------------- */
/* PRCR is the protect register: write 0xA50B to unlock the SYSC clock/low-power
 * registers (PRC0 | PRC1) before changing module-stop bits, 0xA500 to re-lock.
 * MSTPCRB gates the SCI modules: MSTPB31 = SCI0 ... MSTPB22 = SCI9 (reversed). For
 * SCI2 the gate is MSTPB29. A module is RUNNING when its bit is 0. */
#define SYSTEM_BASE            0x4001E000u
#define SYSTEM_PRCR            REG16(SYSTEM_BASE + 0x3FEu)   /* protect register */
#define SYSTEM_MSTPCRB         REG32(0x40047000u)           /* module stop B    */
#define SYSTEM_PRCR_KEY_UNLOCK 0xA50Bu   /* unlock PRC0 (clock) + PRC1 (lp)     */
#define SYSTEM_PRCR_KEY_LOCK   0xA500u
#define SYSTEM_MSTPB_SCI2      (1u << 29) /* SCI2 module-stop bit               */

/* ----- Flash (FACI / FCU code-flash command interface) --------------------- */
/* RA code flash is programmed through the Flash Application Command Interface
 * (FACI) of the FCU. Sequence (high-speed mode, code flash P/E):
 *   1. FENTRYR = 0xAA01    -> enter code-flash P/E mode (key 0xAA in [15:8]).
 *   2. Erase a block: issue the FACI command stream 0x20 (block erase), set
 *      FSADDR to the block, then 0xD0 (confirm); poll FSTATR.FRDY.
 *   3. Program a 8-byte line: command 0xE8, count, the data half-words, then 0xD0;
 *      poll FSTATR.FRDY. Program granularity is 8 bytes; block erase is 2 KB.
 *   4. FENTRYR = 0xAA00    -> return to read mode.
 * NOTE (TODO HW): the precise FACI command byte stream and the exact FACI command
 * window address differ subtly between RA parts; the encoding below is a PLAUSIBLE,
 * documented reconstruction for the R7FA4M1AB. It is structurally correct and
 * compiles/links cleanly, but the byte-exact sequence must be validated against the
 * RA4M1 flash chapter / Renesas FSP r_flash_lp driver on real silicon. */
#define FACI_BASE              0x407E0000u   /* FACI / FCU register block        */
#define FACI_CMD8              REG8 (0x407E0000u) /* FACI command issuing (8-bit) */
#define FACI_CMD16             REG16(0x407E0000u) /* FACI command issuing (16-bit)*/
#define FLASH_FSADDR           REG32(FACI_BASE + 0x0110u) /* P/E start address    */
#define FLASH_FEADDR           REG32(FACI_BASE + 0x0114u) /* P/E end address      */
#define FLASH_FSTATR           REG32(FACI_BASE + 0x0080u) /* flash status         */
#define FLASH_FENTRYR          REG16(FACI_BASE + 0x0084u) /* flash P/E entry      */
#define FLASH_FRESETR          REG8 (FACI_BASE + 0x0124u) /* flash reset          */
#define FLASH_FSTATR_FRDY      (1u << 15)   /* flash ready (command complete)   */
#define FLASH_FSTATR_ILGLERR   (1u << 14)   /* illegal command error            */
#define FLASH_FSTATR_ERSERR    (1u << 5)    /* erase error                      */
#define FLASH_FSTATR_PRGERR    (1u << 4)    /* program error                    */
#define FLASH_FENTRYR_CF_PE    0xAA01u      /* enter code-flash P/E mode        */
#define FLASH_FENTRYR_READ     0xAA00u      /* return to read mode              */
#define FACI_CMD_PROGRAM       0xE8u        /* program command                  */
#define FACI_CMD_BLOCK_ERASE   0x20u        /* block erase command              */
#define FACI_CMD_CONFIRM       0xD0u        /* confirm / final data             */
#define FACI_CMD_STATUS_CLEAR  0x50u        /* clear status                     */
#define FACI_CMD_FORCED_STOP   0xB3u        /* forced stop                      */
#define RA4M1_FLASH_BLOCK_SIZE 2048u        /* code-flash block erase = 2 KB    */
#define RA4M1_FLASH_LINE_SIZE  8u           /* program granularity = 8 bytes    */

/* ----- SCI2 @ 0x40070040 (Serial Communications Interface, async UART) ------ */
/* Each SCI block is 0x20 bytes; SCI2 base = SCI0 base (0x40070000) + 2*0x20.
 * Polled async UART (Arduino UNO R4: SCI2 on P301 RXD / P302 TXD). Bit-rate is set
 * by BRR with SMR.CKS = clock-source divider; the formula for n=0 (PCLKB/1) is
 * BRR = PCLKB / (32 * baud) - 1. On the MOCO reset clock PCLKB = 8 MHz. */
#define SCI2_BASE              0x40070040u
#define SCI2_SMR               REG8 (SCI2_BASE + 0x00u)   /* serial mode (async) */
#define SCI2_BRR               REG8 (SCI2_BASE + 0x01u)   /* bit-rate register   */
#define SCI2_SCR               REG8 (SCI2_BASE + 0x02u)   /* serial control      */
#define SCI2_TDR               REG8 (SCI2_BASE + 0x03u)   /* transmit data       */
#define SCI2_SSR               REG8 (SCI2_BASE + 0x04u)   /* serial status       */
#define SCI2_RDR               REG8 (SCI2_BASE + 0x05u)   /* receive data        */
#define SCI2_SEMR              REG8 (SCI2_BASE + 0x07u)   /* serial extended mode */
#define SCR_TE                 (1u << 5)   /* transmit enable                   */
#define SCR_RE                 (1u << 4)   /* receive enable                    */
#define SCR_TIE                (1u << 7)   /* transmit-interrupt enable         */
#define SCR_RIE                (1u << 6)   /* receive-interrupt enable          */
#define SSR_TDRE               (1u << 7)   /* transmit data register empty      */
#define SSR_RDRF               (1u << 6)   /* receive data register full        */
#define SSR_ORER               (1u << 5)   /* overrun error                     */
#define SSR_FER                (1u << 4)   /* framing error                     */
#define SSR_PER                (1u << 3)   /* parity error                      */
#define RA4M1_PCLKB_HZ         8000000u    /* MOCO reset clock = 8 MHz          */

/* ----- Port function select (PFS) and PORT1 (LED) -------------------------- */
/* Each pin has a 32-bit PmnPFS register: PORTm base = 0x40040800 + m*0x40, plus
 * 4*n for pin n. PDR (bit 2) sets output direction; PODR (bit 0) is the output
 * data; PMR (bit 16) switches the pin to a peripheral; PSEL[4:0] (bits 24..28)
 * selects which peripheral. Arduino UNO R4 Minima on-board LED = D13 = P102. */
#define PFS_BASE               0x40040800u  /* PmnPFS array base                 */
#define PFS_PWPR               REG8(0x40040D03u) /* PFS write-protect register   */
#define PFS_PWPR_B0WI          (1u << 7)    /* disable PFSWE protection bit      */
#define PFS_PWPR_PFSWE         (1u << 6)    /* enable PFS register writes        */
#define PFS_PmnPFS(m, n)       REG32(PFS_BASE + (uint32_t)(m) * 0x40u + (uint32_t)(n) * 4u)
#define PFS_PODR               (1u << 0)    /* port output data (PmnPFS)         */
#define PFS_PDR                (1u << 2)    /* port direction = output (PmnPFS)  */
#define PFS_PMR                (1u << 16)   /* pin-mode: use peripheral function */
#define PFS_PSEL_SCI           (0x04u << 24) /* PSEL = SCI (async UART) function */
#define RA4M1_LED_PORT         1u           /* PORT1                             */
#define RA4M1_LED_PIN          2u           /* P102 = Arduino UNO R4 D13 LED     */

/* SCI2 pin mux: P301 = RXD2, P302 = TXD2 (PSEL=0b00100 SCI function on RA4M1).  */
#define RA4M1_SCI2_RXD_PORT    3u
#define RA4M1_SCI2_RXD_PIN     1u           /* P301 = RXD2                       */
#define RA4M1_SCI2_TXD_PORT    3u
#define RA4M1_SCI2_TXD_PIN     2u           /* P302 = TXD2                       */

#endif /* RA4M1_REGS_H */

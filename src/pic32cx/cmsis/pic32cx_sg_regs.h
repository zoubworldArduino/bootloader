/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file pic32cx_sg_regs.h
 * \brief MINIMAL, hand-written PIC32CX-SG (Microchip, Cortex-M4F, ARMv7E-M)
 *        register definitions for the bootloader. Covers the SG61 family
 *        (PIC32CX1025SG61100 / PIC32CX1025SG61128).
 *
 *  Why hand-written and FLAT-style:
 *  --------------------------------
 *  The PIC32CX-SG is the Cortex-M4F sibling of the (Cortex-M33) PIC32CK/PIC32CZ
 *  ports: it carries the SAME54-generation SERCOM, NVMCTRL (block-erase,
 *  command-in-CTRLB, byte ADDR — module family U2409), PORT (U2210), GCLK, MCLK
 *  and OSCCTRL IP. As with the PIC32CZ port (src/pic32cz/cmsis/pic32cz_regs.h) we
 *  follow the repo convention of a small FLAT header defining only the peripherals
 *  the bootloader touches.
 *
 *  REAL-vs-PLACEHOLDER status:
 *  ---------------------------
 *  The official Microchip PIC32CX-SG61_DFP IS installed, so unlike the PIC32CZ port
 *  the peripheral BASE ADDRESSES, memory map and register offsets below are REAL,
 *  read from the DFP (atdf + CMSIS component/instance headers), not placeholders:
 *    - flash/SRAM origin+size, NVMCTRL/PORT/SERCOM0/GCLK/MCLK/OSCCTRL bases,
 *    - NVMCTRL CMD/offsets, 8 KB block / 512 B page,
 *    - PORT offsets + 4 groups (PA..PD), SERCOM0 GCLK core id 7, APBA bit 12.
 *  SERCOM/PORT bit ENCODINGS are the standard SAM SERCOM/PORT family (verified
 *  against this repo's SAME54 component headers). Toolchain-verified for a clean
 *  COMPILE+LINK (arm-none-eabi-gcc, -mcpu=cortex-m4); not validated on silicon.
 *
 *  Memory map (PIC32CX1025SG61xxx): 1 MB flash @ 0x00000000 (XIP), 256 KB SRAM @
 *  0x20000000. NVMCTRL: 512 B page (write), 8 KB block (erase), byte ADDR.
 */
#ifndef PIC32CX_SG_REGS_H
#define PIC32CX_SG_REGS_H

#include <stdint.h>

/* ----- CMSIS Cortex-M4F core (ARMv7E-M; VTOR, FPU, DSP, MPU) ---------------- */
typedef enum IRQn {
    /* ARMv7E-M processor exceptions */
    NonMaskableInt_IRQn   = -14,
    HardFault_IRQn        = -13,
    MemoryManagement_IRQn = -12,
    BusFault_IRQn         = -11,
    UsageFault_IRQn       = -10,
    SVCall_IRQn           =  -5,
    DebugMonitor_IRQn     =  -4,
    PendSV_IRQn           =  -2,
    SysTick_IRQn          =  -1,
    /* The bootloader is fully polled; peripheral IRQs are not used. */
    SERCOM0_0_IRQn        =  46,
} IRQn_Type;

#define __CM4_REV              0x0001U   /* Cortex-M4 r0p1                       */
#define __FPU_PRESENT          1U        /* M4F single-precision FPU            */
#define __MPU_PRESENT          1U        /* ARMv7-M MPU                         */
#define __VTOR_PRESENT         1U        /* ARMv7-M has VTOR                    */
#define __NVIC_PRIO_BITS       3U        /* PIC32CX-SG: 3 priority bits         */
#define __Vendor_SysTickConfig 0U
#define __FPU_DP               0U        /* single precision only               */

#include <core_cm4.h>

#define REG8(a)  (*(volatile uint8_t  *)(uintptr_t)(a))
#define REG16(a) (*(volatile uint16_t *)(uintptr_t)(a))
#define REG32(a) (*(volatile uint32_t *)(uintptr_t)(a))

/* ----- Memory map bases (PIC32CX1025SG61xxx) — REAL, from DFP linker ---------*/
#define PIC32CX_FLASH_BASE  0x00000000u  /* 1 MB internal flash, XIP            */
#define PIC32CX_RAM_BASE    0x20000000u  /* 256 KB SRAM                         */
#define PIC32CX_FLASH_SIZE  (1024u * 1024u)
#define PIC32CX_RAM_SIZE    (256u * 1024u)

/* ----- NVMCTRL (SAME54-generation, module family U2409) @ 0x41004000 -------- *
 * REAL base+offsets from DFP. Command in CTRLB (CMD[6:0] | CMDEX key 0xA5 at    *
 * [15:8]); ADDR is a full BYTE address; completion = STATUS.READY + INTFLAG.DONE.*
 * Erase unit = 8 KB block, write granularity = 512 B page (manual write mode).  */
#define NVMCTRL_BASE        0x41004000u
#define NVMCTRL_CTRLA       REG32(NVMCTRL_BASE + 0x00u)
#define NVMCTRL_CTRLB       REG32(NVMCTRL_BASE + 0x04u)
#define NVMCTRL_INTFLAG     REG16(NVMCTRL_BASE + 0x10u)
#define NVMCTRL_STATUS      REG16(NVMCTRL_BASE + 0x12u)
#define NVMCTRL_ADDR        REG32(NVMCTRL_BASE + 0x14u)

/* CTRLA: AUTOWS (auto wait states), WMODE field [5:4] (0 = MANual). */
#define NVMCTRL_CTRLA_AUTOWS   (1u << 2)
#define NVMCTRL_CTRLA_WMODE_Msk (0x3u << 4)
#define NVMCTRL_CTRLA_WMODE_MAN (0x0u << 4)
/* CTRLB: CMD[6:0], CMDEX key 0xA5 at [15:8]. (CMD values REAL from DFP.) */
#define NVMCTRL_CTRLB_CMDEX_KEY (0xA5u << 8)
#define NVMCTRL_CTRLB_CMD_EP    0x00u   /* Erase Page                            */
#define NVMCTRL_CTRLB_CMD_EB    0x01u   /* Erase Block (8 KB)                    */
#define NVMCTRL_CTRLB_CMD_WP    0x03u   /* Write Page                            */
#define NVMCTRL_CTRLB_CMD_PBC   0x15u   /* Page Buffer Clear                     */
/* STATUS / INTFLAG. */
#define NVMCTRL_STATUS_READY    (1u << 0)
#define NVMCTRL_INTFLAG_DONE    (1u << 0)

#define PIC32CX_FLASH_PAGE_SIZE  512u   /* write granularity (REAL)              */
#define PIC32CX_FLASH_BLOCK_SIZE 8192u  /* erase granularity (16 pages, REAL)    */

/* ----- MCLK @ 0x40000800 (bus clock gating) — REAL base ----------------------*
 * SERCOM0 is on the APBA bus (APBAMASK bit 12 = 0x1000), per the DFP.           */
#define MCLK_BASE           0x40000800u
#define MCLK_APBAMASK       REG32(MCLK_BASE + 0x14u)
#define MCLK_APBBMASK       REG32(MCLK_BASE + 0x18u)
#define MCLK_APBCMASK       REG32(MCLK_BASE + 0x1Cu)
#define MCLK_APBAMASK_SERCOM0 (1u << 12)  /* SERCOM0 APBA clock enable (REAL)    */

/* ----- GCLK @ 0x40001C00 (peripheral channel clocks) — REAL base+offsets -----*
 * GENCTRL[] @ 0x20, PCHCTRL[] @ 0x80. PCHCTRL: GEN[3:0], CHEN at bit 6.         */
#define GCLK_BASE           0x40001C00u
#define GCLK_SYNCBUSY       REG32(GCLK_BASE + 0x04u)
#define GCLK_GENCTRL(n)     REG32(GCLK_BASE + 0x20u + 4u*(n))
#define GCLK_PCHCTRL(n)     REG32(GCLK_BASE + 0x80u + 4u*(n))
#define GCLK_PCHCTRL_GEN_GCLK0 0u
#define GCLK_PCHCTRL_CHEN   (1u << 6)
#define GCLK_PCHID_SERCOM0_CORE 7u        /* SERCOM0 core GCLK channel (REAL)    */

/* ----- OSCCTRL @ 0x40001000 (reset oscillator) — REAL base -------------------*
 * At reset the device runs from the internal DFLL48M (open loop) on GCLK0 →     *
 * core, sufficient for the polled bootloader. STATUS @ +0x10, DFLLRDY bit 8.    */
#define OSCCTRL_BASE        0x40001000u
#define OSCCTRL_STATUS      REG32(OSCCTRL_BASE + 0x10u)
#define OSCCTRL_STATUS_DFLLRDY (1u << 8)
#define PIC32CX_GCLK0_HZ    48000000u   /* DFLL48M open-loop reset clock         */

/* ----- PORT (GPIO, U2210) @ 0x41008000 — REAL base ---------------------------*
 * Per-group block (0x80): DIRSET @0x08, DIRCLR @0x04, OUTSET @0x18, OUTCLR @0x14,*
 * IN @0x20, PMUX[16] @0x30, PINCFG[32] @0x40. group 0=PA,1=PB,2=PC,3=PD.        */
#define PORT_BASE           0x41008000u
#define PORT_GROUP_SIZE     0x80u
#define PORT_DIRSET(g)      REG32(PORT_BASE + (g)*PORT_GROUP_SIZE + 0x08u)
#define PORT_DIRCLR(g)      REG32(PORT_BASE + (g)*PORT_GROUP_SIZE + 0x04u)
#define PORT_OUTSET(g)      REG32(PORT_BASE + (g)*PORT_GROUP_SIZE + 0x18u)
#define PORT_OUTCLR(g)      REG32(PORT_BASE + (g)*PORT_GROUP_SIZE + 0x14u)
#define PORT_IN(g)          REG32(PORT_BASE + (g)*PORT_GROUP_SIZE + 0x20u)
#define PORT_PMUX(g, n)     REG8 (PORT_BASE + (g)*PORT_GROUP_SIZE + 0x30u + (n))
#define PORT_PINCFG(g, p)   REG8 (PORT_BASE + (g)*PORT_GROUP_SIZE + 0x40u + (p))
#define PORT_PINCFG_PMUXEN  (1u << 0)
#define PORT_PINCFG_INEN    (1u << 1)
#define PORT_PINCFG_PULLEN  (1u << 2)

/* ----- SERCOM0 (USART mode) @ 0x40003000 — REAL base -------------------------*
 * Polled async USART, internal clock, 16x oversampling. Same register revision  *
 * as the SAME54 SERCOM (offsets and bit positions verified against the DFP).    */
#define SERCOM0_BASE        0x40003000u
#define SERCOM0_CTRLA       REG32(SERCOM0_BASE + 0x00u)
#define SERCOM0_CTRLB       REG32(SERCOM0_BASE + 0x04u)
#define SERCOM0_BAUD        REG16(SERCOM0_BASE + 0x0Cu)
#define SERCOM0_INTFLAG     REG8 (SERCOM0_BASE + 0x18u)
#define SERCOM0_STATUS      REG16(SERCOM0_BASE + 0x1Au)
#define SERCOM0_SYNCBUSY    REG32(SERCOM0_BASE + 0x1Cu)
#define SERCOM0_DATA        REG16(SERCOM0_BASE + 0x28u)

/* CTRLA bits */
#define SERCOM_USART_CTRLA_SWRST   (1u << 0)
#define SERCOM_USART_CTRLA_ENABLE  (1u << 1)
#define SERCOM_USART_CTRLA_MODE(v) (((v) & 0x7u) << 2)   /* 1 = USART int. clk   */
#define SERCOM_USART_CTRLA_MODE_USART_INT_CLK SERCOM_USART_CTRLA_MODE(1u)
#define SERCOM_USART_CTRLA_TXPO(v) (((v) & 0x3u) << 16)
#define SERCOM_USART_CTRLA_RXPO(v) (((v) & 0x3u) << 20)
#define SERCOM_USART_CTRLA_DORD    (1u << 30)            /* 1 = LSB first        */
/* CTRLB bits */
#define SERCOM_USART_CTRLB_CHSIZE(v) ((v) & 0x7u)        /* 0 = 8-bit            */
#define SERCOM_USART_CTRLB_TXEN    (1u << 16)
#define SERCOM_USART_CTRLB_RXEN    (1u << 17)
/* SYNCBUSY / INTFLAG bits */
#define SERCOM_USART_SYNCBUSY_SWRST  (1u << 0)
#define SERCOM_USART_SYNCBUSY_ENABLE (1u << 1)
#define SERCOM_USART_SYNCBUSY_CTRLB  (1u << 2)
#define SERCOM_USART_INTFLAG_DRE   (1u << 0)
#define SERCOM_USART_INTFLAG_TXC   (1u << 1)
#define SERCOM_USART_INTFLAG_RXC   (1u << 2)

#endif /* PIC32CX_SG_REGS_H */

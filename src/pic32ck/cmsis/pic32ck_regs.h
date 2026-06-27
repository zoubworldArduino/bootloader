/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file pic32ck_regs.h
 * \brief MINIMAL, hand-written PIC32CK2051SG01100 (Microchip, Cortex-M33,
 *        ARMv8-M MAINLINE, TrustZone) register definitions for the bootloader.
 *
 *  Why hand-written and FLAT-style:
 *  --------------------------------
 *  The official Microchip PIC32CK_SG_DFP CMSIS device headers were NOT reachable
 *  from the build sandbox to be vendored. The PIC32CK is a Cortex-M33 evolution of
 *  the Atmel/Microchip SAM platform: it carries the SAME51-generation SERCOM,
 *  NVMCTRL (block-erase, command-in-CTRLB, byte ADDR — module family U2409),
 *  PORT, GCLK, MCLK and OSCCTRL IP. As with the SAML11 port (see
 *  src/saml11/cmsis/saml11_regs.h) we follow the repo convention for vendors whose
 *  DFP is unavailable: a small FLAT header defining only the peripherals the
 *  bootloader touches.
 *
 *  UNVERIFIED: the bit encodings/register offsets below are modelled on the Atmel
 *  SAM SERCOM/NVMCTRL/PORT/GCLK families (verified against this repo's SAME51 and
 *  SAML21 component headers). The peripheral BASE ADDRESSES are PIC32CK-plausible
 *  placeholders pending the official Microchip PIC32CK DFP. This header is
 *  toolchain-verified for a clean COMPILE+LINK (arm-none-eabi-gcc, -mcpu=cortex-m33)
 *  only; it has not been validated on silicon. Replace with the official DFP when
 *  it can be vendored.
 *
 *  TrustZone: PIC32CK SG is an ARMv8-M mainline core with TrustZone-M + IDAU. At
 *  reset the whole device is Secure and no SAU is configured, so a Secure-only
 *  bootloader runs with full access. The bootloader IGNORES security (no SAU/IDAU
 *  programming, no NS callable veneers); all addresses below are Secure aliases.
 *
 *  Memory map (PIC32CK2051SG01100): 2 MB flash @ 0x00000000 (XIP), 256 KB SRAM @
 *  0x20000000. NVMCTRL: 512 B page (write), 8 KB block (erase), byte ADDR.
 */
#ifndef PIC32CK_REGS_H
#define PIC32CK_REGS_H

#include <stdint.h>

/* ----- CMSIS Cortex-M33 core (ARMv8-M mainline; VTOR, FPU, DSP, MPU, SAU) ---- */
typedef enum IRQn {
    /* ARMv8-M mainline processor exceptions */
    NonMaskableInt_IRQn   = -14,
    HardFault_IRQn        = -13,
    MemoryManagement_IRQn = -12,
    BusFault_IRQn         = -11,
    UsageFault_IRQn       = -10,
    SecureFault_IRQn      =  -9,
    SVCall_IRQn           =  -5,
    DebugMonitor_IRQn     =  -4,
    PendSV_IRQn           =  -2,
    SysTick_IRQn          =  -1,
    /* The bootloader is fully polled; peripheral IRQs are not used. */
    SERCOM0_0_IRQn        =  46,
} IRQn_Type;

#define __CM33_REV             0x0000U   /* Cortex-M33 r0p0                       */
#define __FPU_PRESENT          1U        /* M33 single-precision FPU             */
#define __DSP_PRESENT          1U        /* Armv8-M DSP extension                */
#define __MPU_PRESENT          1U        /* ARMv8-M MPU                          */
#define __SAUREGION_PRESENT    1U        /* SAU regions present (we don't use)   */
#define __VTOR_PRESENT         1U        /* ARMv8-M mainline has VTOR            */
#define __NVIC_PRIO_BITS       3U        /* PIC32CK: 3 priority bits             */
#define __Vendor_SysTickConfig 0U
#define __FPU_DP               0U        /* single precision only                */
#define __ETM_PRESENT          0U

#include <core_cm33.h>

#define REG8(a)  (*(volatile uint8_t  *)(uintptr_t)(a))
#define REG16(a) (*(volatile uint16_t *)(uintptr_t)(a))
#define REG32(a) (*(volatile uint32_t *)(uintptr_t)(a))

/* ----- Memory map bases (PIC32CK2051SG01100, Secure aliases) ---------------- */
#define PIC32CK_FLASH_BASE  0x00000000u  /* 2 MB internal flash, XIP             */
#define PIC32CK_RAM_BASE    0x20000000u  /* 256 KB SRAM                          */
#define PIC32CK_FLASH_SIZE  (2u * 1024u * 1024u)
#define PIC32CK_RAM_SIZE    (256u * 1024u)

/* ----- NVMCTRL (SAME51-generation, module family U2409) @ 0x41004000 -------- *
 * Command lives in CTRLB (CMD[6:0] | CMDEX key 0xA5 at [15:8]); ADDR is a full   *
 * BYTE address; completion = STATUS.READY + INTFLAG.DONE. Erase unit = 8 KB      *
 * block, write granularity = 512 B page (manual write mode).                    */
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
/* CTRLB: CMD[6:0], CMDEX key 0xA5 at [15:8]. */
#define NVMCTRL_CTRLB_CMDEX_KEY (0xA5u << 8)
#define NVMCTRL_CTRLB_CMD_EP    0x00u   /* Erase Page                            */
#define NVMCTRL_CTRLB_CMD_EB    0x01u   /* Erase Block (8 KB)                    */
#define NVMCTRL_CTRLB_CMD_WP    0x03u   /* Write Page                            */
#define NVMCTRL_CTRLB_CMD_PBC   0x15u   /* Page Buffer Clear                     */
/* STATUS / INTFLAG. */
#define NVMCTRL_STATUS_READY    (1u << 0)
#define NVMCTRL_INTFLAG_DONE    (1u << 0)

#define PIC32CK_FLASH_PAGE_SIZE  512u   /* write granularity                     */
#define PIC32CK_FLASH_BLOCK_SIZE 8192u  /* erase granularity (16 pages)          */

/* ----- MCLK @ 0x40000800 (bus clock gating) -------------------------------- */
#define MCLK_BASE           0x40000800u
#define MCLK_APBAMASK       REG32(MCLK_BASE + 0x14u)
#define MCLK_APBBMASK       REG32(MCLK_BASE + 0x18u)
#define MCLK_APBCMASK       REG32(MCLK_BASE + 0x1Cu)
#define MCLK_APBCMASK_SERCOM0 (1u << 1)   /* SERCOM0 APBC clock enable           */

/* ----- GCLK @ 0x40001C00 (peripheral channel clocks) ----------------------- *
 * GENCTRL[] @ 0x20, PCHCTRL[] @ 0x80. PCHCTRL: GEN[3:0], CHEN at bit 6.        */
#define GCLK_BASE           0x40001C00u
#define GCLK_SYNCBUSY       REG32(GCLK_BASE + 0x04u)
#define GCLK_GENCTRL(n)     REG32(GCLK_BASE + 0x20u + 4u*(n))
#define GCLK_PCHCTRL(n)     REG32(GCLK_BASE + 0x80u + 4u*(n))
#define GCLK_PCHCTRL_GEN_GCLK0 0u
#define GCLK_PCHCTRL_CHEN   (1u << 6)
#define GCLK_PCHID_SERCOM0_CORE 7u        /* SERCOM0 core GCLK channel           */

/* ----- OSCCTRL @ 0x40001000 (reset oscillator) ----------------------------- *
 * At reset the device runs from the internal DFLL48M open-loop on GCLK0 → core, *
 * sufficient for the polled bootloader (see PIC32CK_CORE_HZ).                   */
#define OSCCTRL_BASE        0x40001000u
#define OSCCTRL_STATUS      REG32(OSCCTRL_BASE + 0x0Cu)
#define OSCCTRL_STATUS_DFLLRDY (1u << 8)
#define PIC32CK_GCLK0_HZ    48000000u   /* DFLL48M open-loop reset clock         */

/* ----- PORT (GPIO) @ 0x40003000 -------------------------------------------- *
 * Per-group block: DIR/OUT at +0x00.., PMUX[16] @0x30, PINCFG[32] @0x40.       *
 * group 0 = PA, group 1 = PB, ...                                             */
#define PORT_BASE           0x40003000u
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

/* ----- SERCOM0 (USART mode) @ 0x42000000 ----------------------------------- *
 * Polled async USART, internal clock, 16x oversampling. Same register revision  *
 * as the SAME51/SAML21 SERCOM (offsets and bit positions verified).            */
#define SERCOM0_BASE        0x42000000u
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

#endif /* PIC32CK_REGS_H */

/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file pic32cm_mc_regs.h
 * \brief MINIMAL, hand-written PIC32CM1216MC00048 (Microchip, Cortex-M0+,
 *        ARMv6-M) register definitions for the bootloader.
 *
 *  Why hand-written and FLAT-style:
 *  --------------------------------
 *  The official Microchip PIC32CM_MC DFP CMSIS device headers were NOT reachable
 *  from the build sandbox to be vendored. The PIC32CM MC family is a Cortex-M0+
 *  member of the Atmel/Microchip SAM platform: it carries the SAMC21-generation
 *  SERCOM, NVMCTRL (module family U2207: command-in-CTRLA, half-word ADDR, 256 B
 *  ROW erase, 64 B page), PORT, GCLK (peripheral-channel PCHCTRL), MCLK and
 *  OSCCTRL IP. As with the SAML11/PIC32CK ports we follow the repo convention for
 *  vendors whose DFP is unavailable: a small FLAT header defining only the
 *  peripherals the bootloader touches. It deliberately shares macro names with the
 *  M23 sibling header (pic32cm_ls_regs.h) so the FLAT src/pic32cm drivers compile
 *  unchanged against either part.
 *
 *  UNVERIFIED: the bit encodings/register offsets below are modelled on the Atmel
 *  SAM SERCOM/NVMCTRL/PORT/GCLK families (verified against this repo's SAMC21 and
 *  SAML21/SAML11 component headers). The peripheral BASE ADDRESSES are
 *  PIC32CM-plausible placeholders pending the official Microchip PIC32CM DFP. This
 *  header is toolchain-verified for a clean COMPILE+LINK (arm-none-eabi-gcc,
 *  -mcpu=cortex-m0plus) only; it has NOT been validated on silicon. Replace with
 *  the official DFP when it can be vendored.
 *
 *  Memory map (PIC32CM1216MC00048): 128 KB flash @ 0x00000000 (XIP), 16 KB SRAM @
 *  0x20000000. NVMCTRL: 64 B page (write), 256 B row (erase), half-word ADDR.
 */
#ifndef PIC32CM_MC_REGS_H
#define PIC32CM_MC_REGS_H

#include <stdint.h>

/* ----- CMSIS Cortex-M0+ core (ARMv6-M; SAM parts implement the VTOR option) -- */
typedef enum IRQn {
    /* ARMv6-M processor exceptions */
    NonMaskableInt_IRQn   = -14,
    HardFault_IRQn        = -13,
    SVCall_IRQn           =  -5,
    PendSV_IRQn           =  -2,
    SysTick_IRQn          =  -1,
    /* The bootloader is fully polled; peripheral IRQs are not used. */
    SERCOM0_IRQn          =   9,
} IRQn_Type;

#define __CM0PLUS_REV          0x0001U   /* Cortex-M0+ r0p1                       */
#define __MPU_PRESENT          1U        /* SAMC21-class MPU                      */
#define __VTOR_PRESENT         1U        /* SAM Cortex-M0+ implements VTOR        */
#define __NVIC_PRIO_BITS       2U        /* PIC32CM MC: 2 priority bits           */
#define __Vendor_SysTickConfig 0U

#include <core_cm0plus.h>

#define REG8(a)  (*(volatile uint8_t  *)(uintptr_t)(a))
#define REG16(a) (*(volatile uint16_t *)(uintptr_t)(a))
#define REG32(a) (*(volatile uint32_t *)(uintptr_t)(a))

/* ----- Memory map bases (PIC32CM1216MC00048) -------------------------------- */
#define PIC32CM_FLASH_BASE  0x00000000u  /* 128 KB internal flash, XIP            */
#define PIC32CM_RAM_BASE    0x20000000u  /* 16 KB SRAM                            */
#define PIC32CM_FLASH_SIZE  (128u * 1024u)
#define PIC32CM_RAM_SIZE    (16u * 1024u)

/* ----- NVMCTRL (SAMC21-generation, module family U2207) @ 0x41004000 -------- *
 * CTRLA: CMD[6:0] | CMDEX key 0xA5 at [15:8]. ADDR is a half-word (byte addr/2). *
 * Erase unit = 256 B ROW (4 pages); write granularity = 64 B page (manual mode). *
 * Completion is signalled by INTFLAG.READY.                                      */
#define NVMCTRL_BASE        0x41004000u
#define NVMCTRL_CTRLA       REG16(NVMCTRL_BASE + 0x00u)  /* R/W 16: control A    */
#define NVMCTRL_CTRLB       REG32(NVMCTRL_BASE + 0x04u)  /* R/W 32: control B    */
#define NVMCTRL_INTFLAG     REG8 (NVMCTRL_BASE + 0x14u)  /* R/W  8: status/clear */
#define NVMCTRL_STATUS      REG16(NVMCTRL_BASE + 0x18u)  /* R/W 16: status       */
#define NVMCTRL_ADDR        REG32(NVMCTRL_BASE + 0x1Cu)  /* R/W 32: half-word a. */

/* CTRLA: [6:0]=CMD, [15:8]=CMDEX (execution key 0xA5). */
#define NVMCTRL_CMDEX_KEY   (0xA5u << 8)
#define NVMCTRL_CMD_ER      0x02u   /* Erase Row                                 */
#define NVMCTRL_CMD_WP      0x04u   /* Write Page                                */
#define NVMCTRL_CMD_PBC     0x44u   /* Page Buffer Clear                         */
/* CTRLB: RWS at [4:1], MANW at bit 7. */
#define NVMCTRL_CTRLB_RWS(v) (((v) & 0xFu) << 1)
#define NVMCTRL_CTRLB_MANW   (1u << 7)
/* INTFLAG. */
#define NVMCTRL_INTFLAG_READY (1u << 0)

#define PIC32CM_FLASH_PAGE_SIZE  64u   /* write granularity                      */
#define PIC32CM_FLASH_ROW_SIZE   256u  /* erase granularity (4 pages)            */

/* ----- MCLK @ 0x40000800 (bus clock gating) -------------------------------- */
#define MCLK_BASE           0x40000800u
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
#define GCLK_PCHID_SERCOM0_CORE 18u       /* SERCOM0 core GCLK channel (SAMC21)  */

/* ----- OSCCTRL @ 0x40001000 (reset oscillator) ----------------------------- *
 * At reset OSC48M is enabled and (÷12) drives GCLK0 -> the CPU at 4 MHz, which   *
 * is sufficient for the polled bootloader (see PIC32CM_CORE_HZ).                 */
#define OSCCTRL_BASE        0x40001000u
#define OSCCTRL_STATUS      REG32(OSCCTRL_BASE + 0x0Cu)
#define OSCCTRL_STATUS_OSCRDY  (1u << 4)  /* OSC48MRDY: reset oscillator ready    */
#define PIC32CM_CORE_HZ     4000000u      /* OSC48M ÷12 = 4 MHz on GCLK0          */

/* ----- PORT (GPIO) @ 0x40003000 -------------------------------------------- *
 * Per-group block: DIRSET/CLR, OUTSET/CLR, IN, PMUX[16] @0x30, PINCFG[32] @0x40. *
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
 * as the SAMC21/SAML21 SERCOM (offsets and bit positions verified).            */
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

#endif /* PIC32CM_MC_REGS_H */

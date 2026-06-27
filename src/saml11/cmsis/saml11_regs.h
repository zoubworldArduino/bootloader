/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file saml11_regs.h
 * \brief MINIMAL, hand-written ATSAML11E16A (Microchip/Atmel, Cortex-M23,
 *        ARMv8-M baseline, TrustZone) register definitions for the bootloader.
 *
 *  Why hand-written and FLAT-style:
 *  --------------------------------
 *  The official Microchip SAML11_DFP CMSIS device headers (saml11e16a.h, sam.h,
 *  component/, instance/ ...) live under /opt/microchip/.../SAML11_DFP and were
 *  NOT reachable from the build sandbox to be vendored. As the mission documents,
 *  those DFP headers are also in the "flat" style (registers like NVMCTRL_CTRLA as
 *  plain uint16, NOT the SAMD/SAMC `.reg`/`.bit` union style), so the SAMD20/SAMC21
 *  union drivers could not be reused regardless. We therefore follow the exact
 *  convention already established in this repo for new vendors whose device header
 *  was unavailable (see src/tm4c123/regs/tm4c123_regs.h, src/nrf52840/...): a small
 *  flat header defining only the peripherals the bootloader touches —
 *    NVMCTRL  (module U2802: self-program flash, ER/WP/PBC, ADDR=half-word),
 *    SERCOM0  (USART, polled),
 *    PORT     (GPIO + peripheral mux for SERCOM pins),
 *    MCLK     (APBC bus clock gating),
 *    GCLK     (peripheral channel clock for SERCOM core),
 *    OSCCTRL  (OSC16M reset oscillator).
 *  Bit encodings and register offsets are identical to the SAML21 family (same IP
 *  generation, verified against the src/saml21/cmsis/component headers); only the
 *  peripheral base addresses (SAML11 memory map) and the SERCOM GCLK peripheral
 *  channel index differ. Build is toolchain-verified (arm-none-eabi-gcc,
 *  -mcpu=cortex-m23). Replace with the official Microchip DFP header when it can be
 *  vendored.
 *
 *  TrustZone: SAML11 is an ARMv8-M baseline core with TrustZone-M and an IDAU. At
 *  reset the whole device is Secure and no SAU is configured, so a Secure-only
 *  bootloader runs with full access to every peripheral and all of flash/RAM. The
 *  bootloader IGNORES security (no SAU/IDAU programming, no NS callable veneers):
 *  all addresses below are the (Secure) peripheral base addresses seen at reset.
 *
 *  Memory map (ATSAML11E16A): 64 KB flash @ 0x00000000 (XIP), 16 KB SRAM @
 *  0x20000000. Flash page = 64 B (write granularity), row = 256 B (erase
 *  granularity). NVMCTRL->ADDR is a half-word (byte address / 2), like SAMD20.
 */
#ifndef SAML11_REGS_H
#define SAML11_REGS_H

#include <stdint.h>

/* ----- CMSIS Cortex-M23 core (ARMv8-M baseline; has VTOR, no FPU) ----------- */
typedef enum IRQn {
    /* ARMv8-M baseline processor exceptions */
    NonMaskableInt_IRQn   = -14,
    HardFault_IRQn        = -13,
    SVCall_IRQn           = -5,
    PendSV_IRQn           = -2,
    SysTick_IRQn          = -1,
    /* The bootloader is fully polled; peripheral IRQs are not used. */
    SERCOM0_IRQn          = 8,
} IRQn_Type;

#define __CM23_REV             0x0000U   /* Cortex-M23 r0p0                       */
#define __FPU_PRESENT          0U        /* M23: no FPU                          */
#define __MPU_PRESENT          1U        /* SAML11 has an ARMv8-M MPU            */
#define __SAUREGION_PRESENT    1U        /* SAU regions present (we don't use)   */
#define __VTOR_PRESENT         1U        /* ARMv8-M baseline has VTOR            */
#define __NVIC_PRIO_BITS       2U        /* SAML11: 2 priority bits              */
#define __Vendor_SysTickConfig 0U
#define __ETM_PRESENT          0U
#define __MTB_PRESENT          1U

#include <core_cm23.h>

#define REG8(a)  (*(volatile uint8_t  *)(uintptr_t)(a))
#define REG16(a) (*(volatile uint16_t *)(uintptr_t)(a))
#define REG32(a) (*(volatile uint32_t *)(uintptr_t)(a))

/* ----- Memory map bases (ATSAML11E16A datasheet, Secure aliases) ------------ */
#define SAML11_FLASH_BASE   0x00000000u  /* 64 KB internal flash, XIP            */
#define SAML11_RAM_BASE     0x20000000u  /* 16 KB SRAM                           */
#define SAML11_FLASH_SIZE   (64u * 1024u)
#define SAML11_RAM_SIZE     (16u * 1024u)

/* ----- NVMCTRL (module U2802) @ 0x41004000 --------------------------------- *
 * Same register layout/encodings as SAMD20/SAML21 NVMCTRL, but accessed FLAT   *
 * (no .reg/.bit union). CTRLA is 16-bit, CTRLB is 32-bit, INTFLAG is 8-bit,    *
 * ADDR is 32-bit and holds a HALF-WORD flash address (byte address >> 1).      */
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
/* INTFLAG: READY at bit 0. */
#define NVMCTRL_INTFLAG_READY (1u << 0)

#define SAML11_FLASH_PAGE_SIZE  64u   /* write granularity                       */
#define SAML11_FLASH_ROW_SIZE   256u  /* erase granularity (4 pages)             */

/* ----- MCLK @ 0x40000800 (bus clock gating) -------------------------------- */
#define MCLK_BASE           0x40000800u
#define MCLK_APBCMASK       REG32(MCLK_BASE + 0x1Cu)
#define MCLK_APBCMASK_SERCOM0 (1u << 0)   /* SERCOM0 APBC clock enable           */

/* ----- GCLK @ 0x40001C00 (peripheral channel clocks) ----------------------- *
 * GENCTRL[] @ 0x20, PCHCTRL[] @ 0x80. PCHCTRL: GEN at [3:0], CHEN at bit 6.    *
 * On SAML11 the SERCOM0 core peripheral channel index is 13 (datasheet GCLK    *
 * peripheral channel table; differs from SAML21's 18).                        */
#define GCLK_BASE           0x40001C00u
#define GCLK_SYNCBUSY       REG32(GCLK_BASE + 0x04u)
#define GCLK_GENCTRL(n)     REG32(GCLK_BASE + 0x20u + 4u*(n))
#define GCLK_PCHCTRL(n)     REG32(GCLK_BASE + 0x80u + 4u*(n))
#define GCLK_GENCTRL_SRC(v) ((v) & 0xFu)
#define GCLK_GENCTRL_SRC_OSC16M 0x6u
#define GCLK_GENCTRL_GENEN  (1u << 8)
#define GCLK_PCHCTRL_GEN_GCLK0 0u
#define GCLK_PCHCTRL_CHEN   (1u << 6)
#define GCLK_PCHID_SERCOM0_CORE 13u

/* ----- OSCCTRL @ 0x40001000 (OSC16M reset oscillator) ---------------------- *
 * At reset OSC16M is enabled and feeds GCLK0 -> the CPU. OSC16M.FSEL selects   *
 * 4/8/12/16 MHz; the reset default is 4 MHz. We keep the reset clock for the   *
 * polled bootloader (see SAML11_GCLK0_HZ).                                     */
#define OSCCTRL_BASE        0x40001000u
#define OSCCTRL_OSC16M      REG32(OSCCTRL_BASE + 0x10u)
#define OSCCTRL_STATUS      REG32(OSCCTRL_BASE + 0x0Cu)
#define OSCCTRL_STATUS_OSC16MRDY (1u << 4)
#define SAML11_GCLK0_HZ     4000000u   /* OSC16M reset divider = 4 MHz on GCLK0  */

/* ----- PORT (GPIO) @ 0x40003000 -------------------------------------------- *
 * Per-group register block (32 bytes of DIR/OUT plus PMUX[16] @0x30 and        *
 * PINCFG[32] @0x40). SAML11E16A is a 32-pin part: group 0 = PA, group 1 = PB.  */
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
 * Polled async USART, internal clock, 16x oversampling. CTRLA/CTRLB are 32-bit,*
 * BAUD 16-bit, INTFLAG 8-bit, STATUS 16-bit, SYNCBUSY 32-bit, DATA 16-bit.     *
 * Offsets and bit positions match SAML21 SERCOM (verified).                   */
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

#endif /* SAML11_REGS_H */

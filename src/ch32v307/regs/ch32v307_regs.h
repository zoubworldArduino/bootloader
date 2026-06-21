/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file ch32v307_regs.h
 * \brief MINIMAL, hand-written CH32V307 (WCH, RISC-V RV32IMAFC, Qingke V4F) registers
 *        for the bootloader. WCH clones the STM32F1 peripheral IP (USART/FLASH/GPIO/RCC)
 *        but renames the registers (STATR/DATAR/BRR/CTLR1, KEYR/CTLR/STATR/ADDR,
 *        APB2PCENR, CFGHR/OUTDR/BSHR). Clean-room from the CH32V307 reference manual /
 *        datasheet (register names/addresses are facts, not copyrightable code); no WCH
 *        SDK header was copied. Build is toolchain-verified (riscv64-unknown-elf-gcc).
 */
#ifndef CH32V307_REGS_H
#define CH32V307_REGS_H

#include <stdint.h>
#define REG32(a) (*(volatile uint32_t *)(a))

/* --- RCC (clock) @ 0x40021000 ------------------------------------------------ */
#define RCC_APB2PCENR       REG32(0x40021018u)   /* APB2 peripheral clock enable */
#define RCC_APB2PCENR_IOPAEN (1u << 2)           /* GPIOA */
#define RCC_APB2PCENR_USART1EN (1u << 14)        /* USART1 */

/* --- GPIOA @ 0x40010800 (STM32F1-style: CFGLR/CFGHR/INDR/OUTDR/BSHR/BCR) ----- */
#define GPIOA_CFGHR         REG32(0x40010804u)   /* config of pins 8..15 */
#define GPIOA_OUTDR         REG32(0x4001080Cu)   /* output data */
#define GPIOA_BSHR          REG32(0x40010810u)   /* bit set/reset (set lo16, reset hi16) */

/* --- USART1 @ 0x40013800 (STM32F1-style; WCH names STATR/DATAR/BRR/CTLR1) ---- */
#define USART1_STATR        REG32(0x40013800u)   /* status (= SR) */
#define USART1_DATAR        REG32(0x40013804u)   /* data   (= DR) */
#define USART1_BRR          REG32(0x40013808u)   /* baud rate */
#define USART1_CTLR1        REG32(0x4001380Cu)   /* control 1 (= CR1) */
#define USART_STATR_RXNE    (1u << 5)            /* read data register not empty */
#define USART_STATR_TC      (1u << 6)            /* transmission complete */
#define USART_STATR_TXE     (1u << 7)            /* transmit data register empty */
#define USART_CTLR1_RE      (1u << 2)            /* receiver enable */
#define USART_CTLR1_TE      (1u << 3)            /* transmitter enable */
#define USART_CTLR1_UE      (1u << 13)           /* USART enable */

/* --- FLASH controller @ 0x40022000 (STM32F1-style FPEC; WCH names *R) -------- */
#define FLASH_KEYR          REG32(0x40022004u)   /* unlock key register */
#define FLASH_STATR         REG32(0x4002200Cu)   /* status (= SR) */
#define FLASH_CTLR          REG32(0x40022010u)   /* control (= CR) */
#define FLASH_ADDR          REG32(0x40022014u)   /* address (for page erase) */
#define FLASH_STATR_BSY     (1u << 0)            /* busy */
#define FLASH_CTLR_PG       (1u << 0)            /* programming */
#define FLASH_CTLR_PER      (1u << 1)            /* page erase */
#define FLASH_CTLR_STRT     (1u << 6)            /* start */
#define FLASH_CTLR_LOCK     (1u << 7)            /* lock */
#define FLASH_KEY1          0x45670123u
#define FLASH_KEY2          0xCDEF89ABu

/* --- Memory map facts -------------------------------------------------------- */
#define CH32_FLASH_ADDR     0x08000000u
#define CH32_FLASH_SIZE     (256u * 1024u)       /* CH32V307: 256-480 KB; conservative */
#define CH32_PAGE_SIZE      4096u                /* standard 4 KB page erase */

#endif /* CH32V307_REGS_H */

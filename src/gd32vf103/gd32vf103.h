/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file gd32vf103.h
 * \brief MINIMAL, UNVERIFIED GD32VF103 (RISC-V RV32IMAC, Bumblebee) registers for the
 *        bootloader. GD32/STM32F1-like peripherals. Build is toolchain-verified
 *        (riscv64-unknown-elf-gcc -march=rv32imac); register values are best-effort
 *        from the GD32VF103 user manual — replace with the official Nuclei/GD headers
 *        when available.
 */
#ifndef GD32VF103_H
#define GD32VF103_H

#include <stdint.h>
#define REG32(a) (*(volatile uint32_t *)(a))

/* RCU (clock) @ 0x40021000 */
#define RCU_APB2EN      REG32(0x40021018u)
#define RCU_APB2EN_PAEN (1u << 2)     /* GPIOA */
#define RCU_APB2EN_USART0EN (1u << 14)

/* GPIOA @ 0x40010800 */
#define GPIOA_CTL1      REG32(0x4001080Cu)   /* config of pins 8..15 */
#define GPIOA_OCTL      REG32(0x40010814u)
#define GPIOA_BOP       REG32(0x40010810u)

/* USART0 @ 0x40013800 */
#define USART0_STAT     REG32(0x40013800u)
#define USART0_DATA     REG32(0x40013804u)
#define USART0_BAUD     REG32(0x40013808u)
#define USART0_CTL0     REG32(0x4001380Cu)
#define USART_STAT_RBNE (1u << 5)
#define USART_STAT_TBE  (1u << 7)
#define USART_STAT_TC   (1u << 6)
#define USART_CTL0_REN  (1u << 2)
#define USART_CTL0_TEN  (1u << 3)
#define USART_CTL0_UEN  (1u << 13)

/* FMC (flash) @ 0x40022000 */
#define FMC_KEY         REG32(0x40022004u)
#define FMC_STAT        REG32(0x4002200Cu)
#define FMC_CTL         REG32(0x40022010u)
#define FMC_ADDR        REG32(0x40022014u)
#define FMC_STAT_BUSY   (1u << 0)
#define FMC_CTL_PG      (1u << 0)
#define FMC_CTL_PER     (1u << 1)
#define FMC_CTL_START   (1u << 6)
#define FMC_CTL_LK      (1u << 7)
#define FMC_KEY1        0x45670123u
#define FMC_KEY2        0xCDEF89ABu

#define GD32_FLASH_ADDR 0x08000000u
#define GD32_FLASH_SIZE (128u * 1024u)
#define GD32_PAGE_SIZE  1024u           /* 1 KB pages */

#endif /* GD32VF103_H */

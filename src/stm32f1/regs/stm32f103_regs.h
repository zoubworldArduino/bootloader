/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file stm32f103_regs.h
 * \brief MINIMAL, hand-written STM32F103xB (STMicroelectronics, Cortex-M3)
 *        register definitions for the bootloader. Only the peripherals the
 *        bootloader needs are defined: RCC (clock enables), FLASH (FPEC F1
 *        self-program), USART1 (polled UART) and GPIOA. Addresses and bit
 *        encodings are FACTS from the STMicroelectronics RM0008 reference manual
 *        / STM32F103x8/B datasheet; no ST CMSIS device header (stm32f1xx.h) was
 *        copied. Build is toolchain-verified (arm-none-eabi-gcc, -mcpu=cortex-m3).
 *
 * STM32F103C8 ("blue pill"): 64 KB flash @ 0x08000000 (XIP), 20 KB RAM @
 * 0x20000000. F1 FPEC differs from the F4: 1 KB pages, half-word (16-bit)
 * programming, FLASH->AR holds the erase address. The bootloader is polled,
 * runs on the HSI 8 MHz reset clock (PCLK2 = 8 MHz), and uses no IRQs.
 */
#ifndef STM32F103_REGS_H
#define STM32F103_REGS_H

#include <stdint.h>

/* ----- CMSIS core (Cortex-M3, ARMv7-M, VTOR present, no FPU) --------------- */
typedef enum IRQn {
    /* Cortex-M3 processor exceptions */
    NonMaskableInt_IRQn   = -14,
    HardFault_IRQn        = -13,
    MemoryManagement_IRQn = -12,
    BusFault_IRQn         = -11,
    UsageFault_IRQn       = -10,
    SVCall_IRQn           = -5,
    DebugMonitor_IRQn     = -4,
    PendSV_IRQn           = -2,
    SysTick_IRQn          = -1,
    /* STM32F103 peripheral IRQ 37 (USART1); the bootloader is polled. */
    USART1_IRQn           = 37,
} IRQn_Type;

#define __CM3_REV              0x0200
#define __MPU_PRESENT          0   /* STM32F103xB Cortex-M3 r2p1 has no MPU      */
#define __NVIC_PRIO_BITS       4   /* 4 priority bits implemented               */
#define __Vendor_SysTickConfig 0

#include <core_cm3.h>

#define REG32(a) (*(volatile uint32_t *)(uintptr_t)(a))

/* ----- Memory map facts (RM0008, Memory map) ------------------------------- */
#define STM32F1_FLASH_BASE   0x08000000u   /* 64 KB internal flash, XIP         */
#define STM32F1_FLASH_SIZE   (64u * 1024u) /* STM32F103C8                       */
#define STM32F1_RAM_BASE     0x20000000u   /* 20 KB SRAM                        */
#define STM32F1_PAGE_SIZE    1024u         /* 1 KB page erase (F103x8/B)        */

/* ----- RCC @ 0x40021000 (Reset and Clock Control) -------------------------- */
#define RCC_APB2ENR          REG32(0x40021018u)   /* APB2 peripheral clock en   */
#define RCC_APB2ENR_AFIOEN   (1u << 0)            /* alternate-function I/O     */
#define RCC_APB2ENR_IOPAEN   (1u << 2)            /* GPIOA                      */
#define RCC_APB2ENR_USART1EN (1u << 14)           /* USART1                     */

/* ----- GPIOA @ 0x40010800 (F1 CRL/CRH/IDR/ODR/BSRR/BRR) -------------------- */
#define GPIOA_CRL            REG32(0x40010800u)   /* config pins 0..7           */
#define GPIOA_CRH            REG32(0x40010804u)   /* config pins 8..15          */
#define GPIOA_IDR            REG32(0x40010808u)   /* input data                 */
#define GPIOA_ODR            REG32(0x4001080Cu)   /* output data                */
#define GPIOA_BSRR           REG32(0x40010810u)   /* bit set(lo16)/reset(hi16)  */
#define GPIOA_BRR            REG32(0x40010814u)   /* bit reset                  */

/* ----- USART1 @ 0x40013800 (F1: SR/DR/BRR/CR1) ----------------------------- */
#define USART1_SR            REG32(0x40013800u)   /* status                     */
#define USART1_DR            REG32(0x40013804u)   /* data                       */
#define USART1_BRR           REG32(0x40013808u)   /* baud rate                  */
#define USART1_CR1           REG32(0x4001380Cu)   /* control 1                  */
#define USART_SR_RXNE        (1u << 5)            /* read data reg not empty    */
#define USART_SR_TC          (1u << 6)            /* transmission complete      */
#define USART_SR_TXE         (1u << 7)            /* transmit data reg empty    */
#define USART_CR1_RE         (1u << 2)            /* receiver enable            */
#define USART_CR1_TE         (1u << 3)            /* transmitter enable         */
#define USART_CR1_UE         (1u << 13)           /* USART enable               */

/* ----- FLASH (FPEC) @ 0x40022000 (F1 flavour: 1 KB page, half-word prog) --- */
#define FLASH_ACR            REG32(0x40022000u)   /* access control             */
#define FLASH_KEYR           REG32(0x40022004u)   /* unlock key register        */
#define FLASH_SR             REG32(0x4002200Cu)   /* status register            */
#define FLASH_CR             REG32(0x40022010u)   /* control register           */
#define FLASH_AR             REG32(0x40022014u)   /* address (for page erase)   */
#define FLASH_SR_BSY         (1u << 0)            /* busy                       */
#define FLASH_SR_EOP         (1u << 5)            /* end of operation           */
#define FLASH_CR_PG          (1u << 0)            /* programming                */
#define FLASH_CR_PER         (1u << 1)            /* page erase                 */
#define FLASH_CR_STRT        (1u << 6)            /* start                      */
#define FLASH_CR_LOCK        (1u << 7)            /* lock                       */
#define FLASH_KEY1           0x45670123u
#define FLASH_KEY2           0xCDEF89ABu

#endif /* STM32F103_REGS_H */

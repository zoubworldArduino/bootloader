/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file stm32g431_regs.h
 * \brief MINIMAL, hand-written STM32G431 (STMicroelectronics, Cortex-M4F)
 *        register definitions for the bootloader. Only the peripherals the
 *        bootloader needs are defined: RCC (clock enables), FLASH (FPEC G4
 *        self-program), USART2 (polled UART) and GPIOA. Addresses and bit
 *        encodings are FACTS from the STMicroelectronics RM0440 reference manual
 *        / STM32G431 datasheet; no ST CMSIS device header (stm32g4xx.h) was
 *        copied. Build is toolchain-verified (arm-none-eabi-gcc, -mcpu=cortex-m4).
 *
 * STM32G431 (Nucleo-G431): 128 KB flash @ 0x08000000 (XIP), 32 KB RAM @
 * 0x20000000. The G4 FPEC differs from the F1 AND the F4: erase is by 2 KB
 * PAGE selected via FLASH->CR.PNB (bits 3:10), programming is by DOUBLE-WORD
 * (64 bits = two consecutive 32-bit stores) with CR.PG; both poll SR.BSY and
 * SR.EOP. The bootloader is polled, runs on the HSI16 16 MHz reset clock
 * (PCLK1 = 16 MHz), and uses no IRQs.
 */
#ifndef STM32G431_REGS_H
#define STM32G431_REGS_H

#include <stdint.h>

/* ----- CMSIS core (Cortex-M4F, ARMv7E-M, VTOR present, FPU) ---------------- */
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
    /* STM32G431 peripheral IRQ 38 (USART2); the bootloader is polled. */
    USART2_IRQn           = 38,
} IRQn_Type;

#define __CM4_REV              0x0001
#define __MPU_PRESENT          1   /* STM32G431 Cortex-M4 has an MPU            */
#define __FPU_PRESENT          1   /* Cortex-M4F single-precision FPU           */
#define __NVIC_PRIO_BITS       4   /* 4 priority bits implemented              */
#define __Vendor_SysTickConfig 0

#include <core_cm4.h>

#define REG32(a) (*(volatile uint32_t *)(uintptr_t)(a))

/* ----- Memory map facts (RM0440, Memory map) ------------------------------- */
#define STM32G4_FLASH_BASE   0x08000000u    /* 128 KB internal flash, XIP       */
#define STM32G4_FLASH_SIZE   (128u * 1024u) /* STM32G431                        */
#define STM32G4_RAM_BASE     0x20000000u    /* 32 KB SRAM                       */
#define STM32G4_PAGE_SIZE    2048u          /* 2 KB page erase (single bank)    */

/* ----- RCC @ 0x40021000 (Reset and Clock Control) -------------------------- */
#define RCC_AHB2ENR          REG32(0x4002104Cu)   /* AHB2 peripheral clock en   */
#define RCC_AHB2ENR_GPIOAEN  (1u << 0)            /* GPIOA                      */
#define RCC_APB1ENR1         REG32(0x40021058u)   /* APB1 peripheral clock en 1 */
#define RCC_APB1ENR1_USART2EN (1u << 17)          /* USART2                     */

/* ----- GPIOA @ 0x48000000 (G4: MODER/OTYPER/.../AFRL/AFRH/BSRR) ------------ */
#define GPIOA_MODER          REG32(0x48000000u)   /* port mode                  */
#define GPIOA_OTYPER         REG32(0x48000004u)   /* output type                */
#define GPIOA_OSPEEDR        REG32(0x48000008u)   /* output speed               */
#define GPIOA_PUPDR          REG32(0x4800000Cu)   /* pull-up/pull-down          */
#define GPIOA_IDR            REG32(0x48000010u)   /* input data                 */
#define GPIOA_ODR            REG32(0x48000014u)   /* output data                */
#define GPIOA_BSRR           REG32(0x48000018u)   /* bit set(lo16)/reset(hi16)  */
#define GPIOA_AFRL           REG32(0x48000020u)   /* alt-function low  (0..7)   */
#define GPIOA_AFRH           REG32(0x48000024u)   /* alt-function high (8..15)  */

/* ----- USART2 @ 0x40004400 (G4: F0/G0-style CR1/BRR/ISR/RDR/TDR) ----------- */
#define USART2_CR1           REG32(0x40004400u)   /* control 1                  */
#define USART2_BRR           REG32(0x4000440Cu)   /* baud rate                  */
#define USART2_ISR           REG32(0x4000441Cu)   /* interrupt and status       */
#define USART2_RDR           REG32(0x40004424u)   /* receive data               */
#define USART2_TDR           REG32(0x40004428u)   /* transmit data              */
#define USART_CR1_UE         (1u << 0)            /* USART enable               */
#define USART_CR1_RE         (1u << 2)            /* receiver enable            */
#define USART_CR1_TE         (1u << 3)            /* transmitter enable         */
#define USART_ISR_RXNE       (1u << 5)            /* read data reg not empty    */
#define USART_ISR_TC         (1u << 6)            /* transmission complete      */
#define USART_ISR_TXE        (1u << 7)            /* transmit data reg empty    */

/* ----- FLASH (FPEC) @ 0x40022000 (G4 flavour: 2 KB page, double-word prog) - */
#define FLASH_ACR            REG32(0x40022000u)   /* access control             */
#define FLASH_KEYR           REG32(0x40022008u)   /* unlock key register        */
#define FLASH_SR             REG32(0x40022010u)   /* status register            */
#define FLASH_CR             REG32(0x40022014u)   /* control register           */
#define FLASH_SR_BSY         (1u << 16)           /* busy                       */
#define FLASH_SR_EOP         (1u << 0)            /* end of operation           */
#define FLASH_CR_PG          (1u << 0)            /* programming                */
#define FLASH_CR_PER         (1u << 1)            /* page erase                 */
#define FLASH_CR_PNB_Pos     3u                   /* page number (bits 3:10)    */
#define FLASH_CR_PNB_Msk     (0xFFu << FLASH_CR_PNB_Pos)
#define FLASH_CR_STRT        (1u << 16)           /* start                      */
#define FLASH_CR_EOPIE       (1u << 24)           /* end-of-op interrupt en     */
#define FLASH_CR_LOCK        (1u << 31)           /* lock                       */
#define FLASH_KEY1           0x45670123u
#define FLASH_KEY2           0xCDEF89ABu

#endif /* STM32G431_REGS_H */

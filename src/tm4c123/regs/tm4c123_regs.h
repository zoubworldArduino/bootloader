/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file tm4c123_regs.h
 * \brief MINIMAL, hand-written TM4C123GH6PM (Texas Instruments Tiva C, Cortex-M4F)
 *        register definitions for the bootloader. The official TI TivaWare / CMSIS
 *        device header (TM4C123GH6PM.h) was NOT present on the build machine, so
 *        only the peripherals the bootloader needs are defined here: SYSCTL (clock
 *        gating), FLASHCTL (FMA/FMD/FMC self-program), UART0 (PL011-like, polled)
 *        and GPIO ports A and F. Addresses and bit encodings are from the TI
 *        TM4C123GH6PM Datasheet (SPMS376). Build is toolchain-verified
 *        (arm-none-eabi-gcc, -mcpu=cortex-m4); replace with the official TI device
 *        header when available. TI = new ARM vendor (Tiva C / Stellaris).
 *
 * The TM4C123GH6PM maps its 256 KB internal flash at 0x00000000 (CPU executes in
 * place) and 32 KB SRAM at 0x20000000. The bootloader is polled, no IRQs are used.
 * Reset clock = PIOSC, the 16 MHz internal precision oscillator.
 */
#ifndef TM4C123_REGS_H
#define TM4C123_REGS_H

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
    /* TM4C123 peripheral IRQ 5 (UART0); the bootloader is polled. */
    UART0_IRQn            = 5,
} IRQn_Type;

#define __CM4_REV              1
#define __MPU_PRESENT          1   /* TM4C123 M4 has an MPU                     */
#define __VTOR_PRESENT         1   /* TM4C123 M4 has VTOR                       */
#define __FPU_PRESENT          1   /* Cortex-M4F single-precision FPU          */
#define __NVIC_PRIO_BITS       3
#define __Vendor_SysTickConfig 0

#include <core_cm4.h>

#define REG32(a) (*(volatile uint32_t *)(uintptr_t)(a))

/* ----- Memory map bases (TM4C123GH6PM datasheet, Memory Map) --------------- */
#define TM4C123_FLASH_BASE     0x00000000u   /* 256 KB internal flash, XIP      */
#define TM4C123_RAM_BASE       0x20000000u   /* 32 KB SRAM                      */

/* ----- System Control (SYSCTL) @ 0x400FE000 -------------------------------- */
/* Run-mode clock gating: set the bit for a peripheral, then read-back to let the
 * clock settle before touching the peripheral's registers.                    */
#define SYSCTL_BASE            0x400FE000u
#define SYSCTL_RCGCGPIO        REG32(SYSCTL_BASE + 0x608u)   /* GPIO run clock  */
#define SYSCTL_RCGCUART        REG32(SYSCTL_BASE + 0x618u)   /* UART run clock  */
#define SYSCTL_PRGPIO          REG32(SYSCTL_BASE + 0xA08u)   /* GPIO ready      */
#define SYSCTL_PRUART          REG32(SYSCTL_BASE + 0xA18u)   /* UART ready      */
#define SYSCTL_RCGCGPIO_R0     (1u << 0)   /* port A                           */
#define SYSCTL_RCGCGPIO_R5     (1u << 5)   /* port F                           */
#define SYSCTL_RCGCUART_R0     (1u << 0)   /* UART0                            */

/* ----- Flash control (FLASHCTL) @ 0x400FD000 ------------------------------- */
/* TI single-bank flash: load FMA with the target address and FMD with a 32-bit
 * word, then write FMC = WRKEY|WRITE to program, or FMC = WRKEY|ERASE to erase a
 * 1 KB page (FMA = page base). The WRITE/ERASE bit self-clears when done.     */
#define FLASHCTL_BASE          0x400FD000u
#define FLASH_FMA              REG32(FLASHCTL_BASE + 0x000u) /* address         */
#define FLASH_FMD              REG32(FLASHCTL_BASE + 0x004u) /* data word       */
#define FLASH_FMC              REG32(FLASHCTL_BASE + 0x008u) /* command         */
#define FLASH_FCRIS            REG32(FLASHCTL_BASE + 0x00Cu) /* raw irq status  */
#define FLASH_FCMISC           REG32(FLASHCTL_BASE + 0x014u) /* masked irq/clr  */
#define FLASH_WRKEY            0xA4420000u   /* command key (bits 31:16)        */
#define FLASH_FMC_WRITE        (1u << 0)     /* program one word                */
#define FLASH_FMC_ERASE        (1u << 1)     /* erase one 1 KB page             */
#define FLASH_FMC_MERASE       (1u << 2)     /* mass erase                      */
#define FLASH_FMC_COMT         (1u << 3)     /* commit register                 */
#define TM4C123_PAGE_SIZE      1024u         /* flash page erase granularity    */

/* ----- UART0 @ 0x4000C000 (PL011-like) ------------------------------------- */
/* Polled: TXFF/RXFE flags in UARTFR gate writes/reads. Baud = IBRD.FBRD divider
 * off the 16 MHz PIOSC: divisor = clk / (16 * baud); FBRD = round(frac * 64).  */
#define UART0_BASE             0x4000C000u
#define UART0_DR               REG32(UART0_BASE + 0x000u)    /* data            */
#define UART0_FR               REG32(UART0_BASE + 0x018u)    /* flags           */
#define UART0_IBRD             REG32(UART0_BASE + 0x024u)    /* int baud div    */
#define UART0_FBRD             REG32(UART0_BASE + 0x028u)    /* frac baud div   */
#define UART0_LCRH             REG32(UART0_BASE + 0x02Cu)    /* line control    */
#define UART0_CTL              REG32(UART0_BASE + 0x030u)    /* control         */
#define UART0_CC               REG32(UART0_BASE + 0xFC8u)    /* clock config    */
#define UART_FR_BUSY           (1u << 3)     /* transmitter busy                */
#define UART_FR_RXFE           (1u << 4)     /* rx FIFO empty                   */
#define UART_FR_TXFF           (1u << 5)     /* tx FIFO full                    */
#define UART_LCRH_FEN          (1u << 4)     /* enable FIFOs                    */
#define UART_LCRH_WLEN_8       (3u << 5)     /* 8-bit word                      */
#define UART_CTL_UARTEN        (1u << 0)     /* UART enable                     */
#define UART_CTL_TXE           (1u << 8)     /* transmit enable                 */
#define UART_CTL_RXE           (1u << 9)     /* receive enable                  */
#define UART_CC_PIOSC          0x5u          /* clock source = PIOSC 16 MHz     */
#define TM4C123_PIOSC_HZ       16000000u     /* reset UART clock = PIOSC        */

/* ----- GPIO (AHB aperture) ------------------------------------------------- */
/* Port A @ 0x40004000 (legacy APB) hosts UART0 on PA0(RX)/PA1(TX). Port F @
 * 0x40025000 hosts the Launchpad RGB LED (PF1 red, PF2 blue, PF3 green). The
 * data register is bit-masked: address bits [9:2] select which pins a write
 * affects; use the +0x3FC alias to address all 8 pins.                        */
#define GPIOA_BASE             0x40004000u
#define GPIOF_BASE             0x40025000u
#define GPIO_DATA(base)        REG32((base) + 0x3FCu)        /* all-pins alias  */
#define GPIO_DIR(base)         REG32((base) + 0x400u)        /* direction       */
#define GPIO_AFSEL(base)       REG32((base) + 0x420u)        /* alt function    */
#define GPIO_DEN(base)         REG32((base) + 0x51Cu)        /* digital enable  */
#define GPIO_PCTL(base)        REG32((base) + 0x52Cu)        /* port mux ctrl   */
/* PCTL nibble value 1 = UART function on PA0/PA1 (TM4C123 signal table).      */
#define GPIO_PCTL_PA0_U0RX     (1u << 0)
#define GPIO_PCTL_PA1_U0TX     (1u << 4)

#endif /* TM4C123_REGS_H */

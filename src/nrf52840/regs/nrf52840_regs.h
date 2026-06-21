/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file nrf52840_regs.h
 * \brief MINIMAL, hand-written nRF52840 (Nordic Semiconductor, Cortex-M4F)
 *        register definitions for the bootloader. The official Nordic MDK / CMSIS
 *        device header (nrf52840.h) was NOT present on the build machine, so only
 *        the peripherals the bootloader needs are defined here: NVMC (flash
 *        self-program), UART0 (legacy polled UART), and GPIO P0. Addresses and bit
 *        encodings are from the nRF52840 Product Specification (Nordic). Build is
 *        toolchain-verified (arm-none-eabi-gcc, -mcpu=cortex-m4); replace with the
 *        official Nordic device header when available.
 *
 * The nRF52840 maps its 1 MB internal flash at 0x00000000 (CPU executes in place)
 * and 256 KB RAM at 0x20000000. The bootloader is polled, no IRQs are used.
 */
#ifndef NRF52840_REGS_H
#define NRF52840_REGS_H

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
    /* nRF52840 peripheral IRQ 2 (UARTE0/UART0); the bootloader is polled. */
    UARTE0_UART0_IRQn     = 2,
} IRQn_Type;

#define __CM4_REV              1
#define __MPU_PRESENT          1   /* nRF52840 M4 has an MPU                    */
#define __VTOR_PRESENT         1   /* nRF52840 M4 has VTOR                      */
#define __FPU_PRESENT          1   /* Cortex-M4F single-precision FPU          */
#define __NVIC_PRIO_BITS       3
#define __Vendor_SysTickConfig 0

#include <core_cm4.h>

#define REG32(a) (*(volatile uint32_t *)(uintptr_t)(a))

/* ----- Memory map bases (nRF52840 PS, Memory) ------------------------------ */
#define NRF52840_FLASH_BASE    0x00000000u   /* 1 MB internal flash, XIP        */
#define NRF52840_RAM_BASE      0x20000000u   /* 256 KB SRAM                     */

/* ----- NVMC @ 0x4001E000 (Non-Volatile Memory Controller) ------------------ */
/* Write: CONFIG=WEN, store 32-bit words straight to mapped flash, poll READY.
 * Erase a 4096-byte page: CONFIG=EEN, ERASEPAGE=page_addr, poll READY.        */
#define NVMC_BASE              0x4001E000u
#define NVMC_READY             REG32(NVMC_BASE + 0x400u)   /* 1 = idle          */
#define NVMC_CONFIG            REG32(NVMC_BASE + 0x504u)
#define NVMC_ERASEPAGE         REG32(NVMC_BASE + 0x508u)   /* write = page addr */
#define NVMC_ERASEPAGEPARTIAL  REG32(NVMC_BASE + 0x50Cu)
#define NVMC_CONFIG_REN        0u   /* read-only                               */
#define NVMC_CONFIG_WEN        1u   /* write enable                            */
#define NVMC_CONFIG_EEN        2u   /* erase enable                            */
#define NRF52840_PAGE_SIZE     4096u

/* ----- UART0 (legacy, @ 0x40002000) ---------------------------------------- */
/* Task/event peripheral. Polled: STARTTX/STARTRX tasks, RXDRDY/TXDRDY events,
 * RXD/TXD data registers. PSEL.* select physical pins; CONNECT bit31 = 0.     */
#define UART0_BASE             0x40002000u
#define UART0_TASK_STARTRX     REG32(UART0_BASE + 0x000u)
#define UART0_TASK_STOPRX      REG32(UART0_BASE + 0x004u)
#define UART0_TASK_STARTTX     REG32(UART0_BASE + 0x008u)
#define UART0_TASK_STOPTX      REG32(UART0_BASE + 0x00Cu)
#define UART0_EVENT_RXDRDY     REG32(UART0_BASE + 0x108u)
#define UART0_EVENT_TXDRDY     REG32(UART0_BASE + 0x11Cu)
#define UART0_ENABLE           REG32(UART0_BASE + 0x500u)
#define UART0_PSEL_RTS         REG32(UART0_BASE + 0x508u)
#define UART0_PSEL_TXD         REG32(UART0_BASE + 0x50Cu)
#define UART0_PSEL_CTS         REG32(UART0_BASE + 0x510u)
#define UART0_PSEL_RXD         REG32(UART0_BASE + 0x514u)
#define UART0_RXD              REG32(UART0_BASE + 0x518u)
#define UART0_TXD              REG32(UART0_BASE + 0x51Cu)
#define UART0_BAUDRATE         REG32(UART0_BASE + 0x524u)
#define UART0_CONFIG           REG32(UART0_BASE + 0x56Cu)
#define UART0_ENABLE_DISABLED  0u
#define UART0_ENABLE_ENABLED   4u
#define UART0_PSEL_DISCONNECT  0x80000000u   /* CONNECT bit (1 = disconnected)  */
/* BAUDRATE register values (Nordic-defined; not a simple divisor). */
#define UART0_BAUD_9600        0x00275000u
#define UART0_BAUD_38400       0x009D5000u
#define UART0_BAUD_115200      0x01D7E000u

/* ----- GPIO P0 @ 0x50000000 ------------------------------------------------ */
#define P0_BASE                0x50000000u
#define P0_OUT                 REG32(P0_BASE + 0x504u)
#define P0_OUTSET              REG32(P0_BASE + 0x508u)
#define P0_OUTCLR              REG32(P0_BASE + 0x50Cu)
#define P0_IN                  REG32(P0_BASE + 0x510u)
#define P0_DIR                 REG32(P0_BASE + 0x514u)
#define P0_DIRSET              REG32(P0_BASE + 0x518u)
#define P0_DIRCLR              REG32(P0_BASE + 0x51Cu)
/* PIN_CNF[n] @ 0x700 + 4*n (direction, input buffer, pull, drive, sense). */
#define P0_PIN_CNF(n)          REG32(P0_BASE + 0x700u + 4u * (n))

#endif /* NRF52840_REGS_H */

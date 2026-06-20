/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file rp2040_regs.h
 * \brief MINIMAL, hand-written RP2040 (Raspberry Pi Pico, dual Cortex-M0+) register
 *        definitions for the bootloader. The Pico SDK was NOT present on the build
 *        machine, so only the peripherals the bootloader needs are defined here:
 *        UART0 (PL011), IO_BANK0, PADS_BANK0, SIO (single-cycle GPIO), RESETS, and
 *        the bootrom function-lookup table. Addresses are from the RP2040 datasheet
 *        (Raspberry Pi). Build is toolchain-verified (arm-none-eabi-gcc,
 *        -mcpu=cortex-m0plus); replace with the official Pico SDK hardware/regs
 *        headers when available.
 *
 * Only one core is used by the bootloader (core 1 stays parked in the bootrom).
 */
#ifndef RP2040_REGS_H
#define RP2040_REGS_H

#include <stdint.h>

/* ----- CMSIS core (Cortex-M0+, ARMv6-M, VTOR present on RP2040) ------------- */
typedef enum IRQn {
    /* Cortex-M0+ processor exceptions */
    NonMaskableInt_IRQn = -14,
    HardFault_IRQn      = -13,
    SVCall_IRQn         = -5,
    PendSV_IRQn         = -2,
    SysTick_IRQn        = -1,
    /* RP2040 IRQ 0 only (TIMER_IRQ_0); the bootloader is polled, no IRQs used. */
    TIMER_IRQ_0_IRQn    = 0,
} IRQn_Type;

#define __CM0PLUS_REV          1
#define __MPU_PRESENT          1   /* RP2040 M0+ has an MPU */
#define __VTOR_PRESENT         1   /* RP2040 M0+ has VTOR (datasheet 2.4.4) */
#define __NVIC_PRIO_BITS       2
#define __Vendor_SysTickConfig 0

#include <core_cm0plus.h>

#define REG32(a) (*(volatile uint32_t *)(uintptr_t)(a))

/* ----- Memory map bases (RP2040 datasheet 2.2) ----------------------------- */
#define RP2040_ROM_BASE        0x00000000u   /* 16 KB boot ROM                 */
#define RP2040_XIP_BASE        0x10000000u   /* QSPI flash, execute-in-place   */
#define RP2040_SRAM_BASE       0x20000000u   /* 264 KB SRAM                    */

/* ----- RESETS @ 0x4000c000 (datasheet 2.14) -------------------------------- */
#define RESETS_BASE            0x4000c000u
#define RESETS_RESET           REG32(RESETS_BASE + 0x00u)
#define RESETS_RESET_DONE      REG32(RESETS_BASE + 0x08u)
/* RESET bit positions (subset). */
#define RESETS_IO_BANK0        (1u << 5)
#define RESETS_PADS_BANK0      (1u << 8)
#define RESETS_UART0           (1u << 22)

/* ----- IO_BANK0 @ 0x40014000 (GPIO function select; datasheet 2.19.6.1) ---- */
#define IO_BANK0_BASE          0x40014000u
/* GPIOn_CTRL is at 0x004 + 8*n; FUNCSEL is the low 5 bits. */
#define IO_BANK0_GPIO_CTRL(n)  REG32(IO_BANK0_BASE + 0x004u + 8u * (n))
#define IO_FUNC_UART           2u    /* GPIO0/1 -> UART0 TX/RX                  */
#define IO_FUNC_SIO            5u    /* software (SIO) GPIO                     */

/* ----- PADS_BANK0 @ 0x4001c000 (pad control; datasheet 2.19.6.3) ----------- */
#define PADS_BANK0_BASE        0x4001c000u
#define PADS_BANK0_GPIO(n)     REG32(PADS_BANK0_BASE + 0x04u + 4u * (n))
#define PADS_IE                (1u << 6)   /* input enable                      */
#define PADS_OD                (1u << 7)   /* output disable                    */

/* ----- SIO @ 0xd0000000 (single-cycle IO; datasheet 2.3.1.7) --------------- */
#define SIO_BASE               0xd0000000u
#define SIO_GPIO_OUT           REG32(SIO_BASE + 0x010u)
#define SIO_GPIO_OUT_SET       REG32(SIO_BASE + 0x014u)
#define SIO_GPIO_OUT_CLR       REG32(SIO_BASE + 0x018u)
#define SIO_GPIO_OE            REG32(SIO_BASE + 0x020u)
#define SIO_GPIO_OE_SET        REG32(SIO_BASE + 0x024u)
#define SIO_GPIO_OE_CLR        REG32(SIO_BASE + 0x028u)

/* ----- UART0 (ARM PrimeCell PL011) @ 0x40034000 (datasheet 4.2.8) ---------- */
#define UART0_BASE             0x40034000u
#define UART0_DR               REG32(UART0_BASE + 0x000u)   /* data            */
#define UART0_FR               REG32(UART0_BASE + 0x018u)   /* flags           */
#define UART0_IBRD             REG32(UART0_BASE + 0x024u)   /* int baud divisor*/
#define UART0_FBRD             REG32(UART0_BASE + 0x028u)   /* frac baud div   */
#define UART0_LCR_H            REG32(UART0_BASE + 0x02cu)   /* line control    */
#define UART0_CR               REG32(UART0_BASE + 0x030u)   /* control         */
/* UARTFR flag bits. */
#define UART_FR_RXFE           (1u << 4)   /* receive FIFO empty                */
#define UART_FR_TXFF           (1u << 5)   /* transmit FIFO full                */
#define UART_FR_BUSY           (1u << 3)   /* UART busy (tx in progress)        */
/* UARTLCR_H bits. */
#define UART_LCR_H_FEN         (1u << 4)   /* enable FIFOs                      */
#define UART_LCR_H_WLEN_8      (3u << 5)   /* 8 data bits                       */
/* UARTCR bits. */
#define UART_CR_UARTEN         (1u << 0)
#define UART_CR_TXE            (1u << 8)
#define UART_CR_RXE            (1u << 9)

/* ----- Bootrom function table (datasheet 2.8.3) ---------------------------- */
/* The bootrom exposes a function-lookup table. 16-bit pointers at fixed offsets
 * in the first 256 bytes of ROM (0x0000..) lead to rom_func_table / rom_lookup.
 * Read through a helper to avoid the compiler's array-bounds heuristic on a
 * constant low address (the ROM really is mapped there on the RP2040). */
#define RP2040_ROM_FUNC_TABLE_ADDR   0x00000014u
#define RP2040_ROM_TABLE_LOOKUP_ADDR 0x00000018u
static inline uint16_t rp2040_rom_hword(uint32_t a)
{
    /* GCC's -Warray-bounds flags any load from a small constant address; the
     * RP2040 bootrom genuinely lives at 0x0000, so suppress it just here. */
#if defined(__GNUC__) && !defined(__clang__)
#  pragma GCC diagnostic push
#  pragma GCC diagnostic ignored "-Warray-bounds"
#endif
    volatile uint16_t *p = (volatile uint16_t *)(uintptr_t)a;
    return *p;
#if defined(__GNUC__) && !defined(__clang__)
#  pragma GCC diagnostic pop
#endif
}
#define RP2040_ROM_FUNC_TABLE   rp2040_rom_hword(RP2040_ROM_FUNC_TABLE_ADDR)
#define RP2040_ROM_TABLE_LOOKUP rp2040_rom_hword(RP2040_ROM_TABLE_LOOKUP_ADDR)

#endif /* RP2040_REGS_H */

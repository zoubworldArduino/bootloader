/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file esp32c3_regs.h
 * \brief MINIMAL, UNVERIFIED ESP32-C3 (Espressif, RISC-V RV32IMC single-core)
 *        register definitions for the bootloader. Hand-written from the
 *        "ESP32-C3 Technical Reference Manual" (peripheral base addresses,
 *        UART0 / GPIO / IO_MUX / SYSTEM); NOT generated from esp-idf headers
 *        (none present on this machine — same precedent as gd32vf103.h).
 *
 *  Build is toolchain-verified (riscv64-unknown-elf-gcc -march=rv32imc -mabi=ilp32);
 *  register *values* are best-effort and MUST be checked against the official
 *  Espressif TRM / esp-idf soc headers before any hardware bring-up.
 *
 *  ESP32-C3 memory model (TRM, "System and Memory"):
 *    - Internal SRAM   : 0x3FC8_0000 (data bus) / 0x4037_C000 (instr bus), 400 KB.
 *    - External flash  : SPI0/SPI1 controller + MMU cache, executed in place (XIP).
 *                        Instruction-bus (IROM) window base  0x4200_0000.
 *                        Data-bus       (DROM) window base   0x3C00_0000.
 *    - The application image lives in EXTERNAL flash; writing it goes through the
 *      SPI flash controller or the ROM SPIFlash routines (see hal_esp32c3.c).
 */
#ifndef ESP32C3_REGS_H
#define ESP32C3_REGS_H

#include <stdint.h>

#define REG32(a) (*(volatile uint32_t *)(uintptr_t)(a))

/* ---- Peripheral base addresses (TRM "Peripheral Address Mapping") ---------- */
#define ESP32C3_UART0_BASE   0x60000000u
#define ESP32C3_GPIO_BASE    0x60004000u
#define ESP32C3_IOMUX_BASE   0x60009000u
#define ESP32C3_SYSTEM_BASE  0x600C0000u   /* SYSTEM (clock/peripheral enables)  */

/* ---- SYSTEM: peripheral clock/reset (subset) ------------------------------ */
/* On reset the ROM bootloader has already brought UART0 and GPIO up; we keep
 * clock-init minimal and rely on the running clock tree (no PLL re-init here). */
#define SYSTEM_PERIP_CLK_EN0_REG  REG32(ESP32C3_SYSTEM_BASE + 0x010u)
#define SYSTEM_PERIP_RST_EN0_REG  REG32(ESP32C3_SYSTEM_BASE + 0x018u)
#define SYSTEM_UART_CLK_EN        (1u << 2)   /* UART0 clock enable bit (TRM)   */

/* ---- UART0 registers (TRM "UART Controller") ------------------------------ */
/* FIFO is accessed through the 32-bit FIFO register at offset 0x0; only the
 * low 8 bits carry data. STATUS exposes RX/TX FIFO counts. */
#define UART0_FIFO_REG       REG32(ESP32C3_UART0_BASE + 0x000u)  /* RW data       */
#define UART0_INT_RAW_REG    REG32(ESP32C3_UART0_BASE + 0x004u)
#define UART0_CLKDIV_REG     REG32(ESP32C3_UART0_BASE + 0x014u)  /* baud divider  */
#define UART0_STATUS_REG     REG32(ESP32C3_UART0_BASE + 0x01Cu)
#define UART0_CONF0_REG      REG32(ESP32C3_UART0_BASE + 0x020u)
#define UART0_CLK_CONF_REG   REG32(ESP32C3_UART0_BASE + 0x078u)

/* STATUS_REG bit fields (TRM): RXFIFO_CNT [9:0], TXFIFO_CNT [23:16]. */
#define UART_RXFIFO_CNT_M    0x3FFu
#define UART_RXFIFO_CNT_S    0u
#define UART_TXFIFO_CNT_M    0xFFu
#define UART_TXFIFO_CNT_S    16u
/* TX FIFO depth is 128 bytes; "tx empty" = TXFIFO_CNT == 0. */
#define UART_TXFIFO_DEPTH    128u

/* ---- GPIO registers (TRM "IO MUX and GPIO Matrix") ------------------------ */
/* GPIO0..31 only (ESP32-C3 has 22 GPIOs, all in the first word). */
#define GPIO_OUT_REG         REG32(ESP32C3_GPIO_BASE + 0x004u)   /* output level  */
#define GPIO_OUT_W1TS_REG    REG32(ESP32C3_GPIO_BASE + 0x008u)   /* set bits      */
#define GPIO_OUT_W1TC_REG    REG32(ESP32C3_GPIO_BASE + 0x00Cu)   /* clear bits    */
#define GPIO_ENABLE_W1TS_REG REG32(ESP32C3_GPIO_BASE + 0x024u)   /* drive-enable  */

/* ---- External-flash XIP windows & layout ---------------------------------- */
#define ESP32C3_FLASH_IROM_BASE  0x42000000u   /* instruction-bus flash window  */
#define ESP32C3_FLASH_SIZE       (4u * 1024u * 1024u)  /* typical 4 MB module    */
#define ESP32C3_FLASH_SECTOR     0x1000u        /* 4 KB erase sector (SPI NOR)   */
#define ESP32C3_FLASH_PAGE       256u           /* 256 B program page (SPI NOR)  */

#endif /* ESP32C3_REGS_H */

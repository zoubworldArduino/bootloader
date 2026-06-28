/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file esp32_regs.h
 * \brief MINIMAL, UNVERIFIED ESP32 (original, Espressif, Xtensa LX6 DUAL-CORE)
 *        register definitions for the bootloader. Hand-written CLEAN-ROOM from the
 *        "ESP32 Technical Reference Manual" (peripheral base addresses, UART0 /
 *        GPIO / DPORT / flash-cache windows); NOT generated from esp-idf "soc"
 *        headers (esp-idf is NOT installed on this machine — same precedent as
 *        esp32c3_regs.h / esp32s3_regs.h).
 *
 *  ⚠️ NON-HARDWARE-VERIFIED: the register *values* below are best-effort from the
 *     TRM and MUST be checked against the official Espressif TRM / esp-idf soc
 *     headers before any hardware bring-up. The port DOES compile/link with
 *     xtensa-esp32-elf-gcc 15.2.0 (see scripts/build_esp32.sh).
 *
 *  WHY THE ORIGINAL ESP32 IS NOT THE S3/C3 LAYOUT:
 *    - Peripherals live in the LEGACY 0x3FF4_xxxx range (UART0 @ 0x3FF40000,
 *      GPIO @ 0x3FF44000) behind the DPORT bus, NOT the 0x6000_0000 window the
 *      S3/C3 use. Peripheral clock gating is the DPORT_PERIP_CLK_EN_REG, not a
 *      SYSTEM_PERIP_CLK_EN0_REG.
 *    - The flash XIP windows are different: instruction bus (IROM) @ 0x400D0000,
 *      data bus (DROM) @ 0x3F400000.
 *    - Internal SRAM is split into SRAM0/1/2: code runs from the SRAM1 IRAM alias
 *      0x40080000..0x400A0000 (128 KB), data from the DRAM alias 0x3FFAE000..end.
 *
 *  ESP32 memory model (TRM, "System and Memory"):
 *    - Internal SRAM   : 520 KB across SRAM0/1/2. IRAM (instruction-bus) alias
 *                        0x4008_0000; DRAM (data-bus) alias 0x3FFA_E000.
 *    - External flash  : SPI0/SPI1 + MMU/cache, executed in place (XIP). IROM
 *                        window 0x400D_0000, DROM window 0x3F40_0000.
 *    - DUAL CORE       : PRO cpu (core 0) runs the bootloader; APP cpu (core 1)
 *                        is left in its ROM-stalled park state.
 *
 *  ISA NOTE: ESP32 is XTENSA LX6 (windowed-register ABI), NOT RISC-V. See
 *  startup_esp32.S for the Xtensa reset path (window init, ROM VECBASE).
 */
#ifndef ESP32_REGS_H
#define ESP32_REGS_H

#include <stdint.h>

#define REG32(a) (*(volatile uint32_t *)(uintptr_t)(a))

/* ---- Peripheral base addresses (TRM "Peripheral Address Mapping") ---------- */
/* LEGACY DPORT range — distinct from the S3/C3 0x6000_0000 window. */
#define ESP32_DPORT_BASE     0x3FF00000u   /* DPORT (clock/peripheral enables)  */
#define ESP32_UART0_BASE     0x3FF40000u
#define ESP32_GPIO_BASE      0x3FF44000u
#define ESP32_RTCCNTL_BASE   0x3FF48000u   /* RTC_CNTL (software-reset register) */
#define ESP32_IOMUX_BASE     0x3FF49000u

/* ---- DPORT: peripheral clock enable (subset) ------------------------------ */
/* On reset the ROM 1st/2nd-stage bootloaders have already configured the PLL,
 * the SPI flash controller and the MMU/cache; we only enable the UART0 clock. */
#define DPORT_PERIP_CLK_EN_REG    REG32(ESP32_DPORT_BASE + 0x0C0u)
#define DPORT_PERIP_RST_EN_REG    REG32(ESP32_DPORT_BASE + 0x0C4u)
#define DPORT_UART_CLK_EN         (1u << 2)   /* UART0 clock enable bit (TRM)   */

/* Compatibility aliases so the shared hal naming (SYSTEM_*) stays readable. */
#define SYSTEM_PERIP_CLK_EN0_REG  DPORT_PERIP_CLK_EN_REG
#define SYSTEM_UART_CLK_EN        DPORT_UART_CLK_EN

/* ---- UART0 registers (TRM "UART Controller") ------------------------------ */
/* Legacy ESP32 UART block: FIFO carries data in the low 8 bits; STATUS holds the
 * RX/TX FIFO counts. There is NO UART_CLK_CONF_REG (that is a newer-gen S3/C3
 * register); the clock comes from APB and is divided by UART_CLKDIV_REG only. */
#define UART0_FIFO_REG       REG32(ESP32_UART0_BASE + 0x000u)  /* RW data        */
#define UART0_INT_RAW_REG    REG32(ESP32_UART0_BASE + 0x004u)
#define UART0_CLKDIV_REG     REG32(ESP32_UART0_BASE + 0x014u)  /* baud divider   */
#define UART0_STATUS_REG     REG32(ESP32_UART0_BASE + 0x01Cu)
#define UART0_CONF0_REG      REG32(ESP32_UART0_BASE + 0x020u)

/* STATUS_REG bit fields (TRM): on the ORIGINAL ESP32 the FIFO counters are 8-bit:
 * RXFIFO_CNT [7:0], TXFIFO_CNT [23:16] (note: S3/C3 widen these to 10 bits). */
#define UART_RXFIFO_CNT_M    0xFFu
#define UART_RXFIFO_CNT_S    0u
#define UART_TXFIFO_CNT_M    0xFFu
#define UART_TXFIFO_CNT_S    16u
/* TX FIFO depth is 128 bytes; "tx empty" = TXFIFO_CNT == 0. */
#define UART_TXFIFO_DEPTH    128u

/* ---- GPIO registers (TRM "IO MUX and GPIO Matrix") ------------------------ */
/* Same block-relative offsets as the S3 (OUT 0x04, W1TS 0x08, W1TC 0x0C,
 * ENABLE_W1TS 0x24); only the base differs. ESP32 has 40 GPIOs over two words;
 * the status LED uses a pin in the first word (GPIO0..31). */
#define GPIO_OUT_REG         REG32(ESP32_GPIO_BASE + 0x004u)   /* output level   */
#define GPIO_OUT_W1TS_REG    REG32(ESP32_GPIO_BASE + 0x008u)   /* set bits       */
#define GPIO_OUT_W1TC_REG    REG32(ESP32_GPIO_BASE + 0x00Cu)   /* clear bits     */
#define GPIO_ENABLE_W1TS_REG REG32(ESP32_GPIO_BASE + 0x024u)   /* drive-enable   */

/* ---- RTC_CNTL: software reset (TRM "Reset and Clock") ---------------------- */
/* On the original ESP32 the system-reset bit is RTC_CNTL_SW_SYS_RST in
 * RTC_CNTL_OPTIONS0_REG (offset 0x00, bit 31). Best-effort from the TRM. */
#define RTC_CNTL_OPTIONS0_REG REG32(ESP32_RTCCNTL_BASE + 0x000u)
#define RTC_CNTL_SW_SYS_RST   (1u << 31)

/* ---- External-flash XIP windows & layout ---------------------------------- */
#define ESP32_FLASH_IROM_BASE  0x400D0000u   /* instruction-bus flash window    */
#define ESP32_FLASH_DROM_BASE  0x3F400000u   /* data-bus flash window           */
#define ESP32_FLASH_SIZE       (4u * 1024u * 1024u)  /* typical 4 MB module      */
#define ESP32_FLASH_SECTOR     0x1000u        /* 4 KB erase sector (SPI NOR)     */
#define ESP32_FLASH_PAGE       256u           /* 256 B program page (SPI NOR)    */

#endif /* ESP32_REGS_H */

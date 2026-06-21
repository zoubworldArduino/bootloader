/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file esp32s3_regs.h
 * \brief MINIMAL, UNVERIFIED ESP32-S3 (Espressif, Xtensa LX7 DUAL-CORE) register
 *        definitions for the bootloader. Hand-written CLEAN-ROOM from the
 *        "ESP32-S3 Technical Reference Manual" (peripheral base addresses,
 *        UART0 / GPIO / SYSTEM / flash-cache windows); NOT generated from
 *        esp-idf "soc" headers (esp-idf is NOT installed on this machine — same
 *        precedent as esp32c3_regs.h and uc3_regs.h).
 *
 *  ⚠️ NON-COMPILABLE PORT: the Xtensa toolchain (xtensa-esp32s3-elf-gcc) and
 *     ESP-IDF are ABSENT here, so this port is WRITTEN but NEITHER compiled NOR
 *     toolchain-verified (unlike the ESP32-C3 RISC-V port, which builds). The
 *     register *values* below are best-effort from the TRM and MUST be checked
 *     against the official Espressif TRM / esp-idf soc headers before any
 *     hardware bring-up. Treated like the AT32UC3 port (written, toolchain-blocked).
 *
 *  ESP32-S3 memory model (TRM, "System and Memory"):
 *    - Internal SRAM   : 512 KB, aliased on the instruction bus (IRAM @ 0x4037_0000)
 *                        and the data bus (DRAM @ 0x3FC8_8000).
 *    - External flash  : SPI0/SPI1 controller + MMU/cache, executed in place (XIP).
 *                        Instruction-bus (IROM) window base  0x4200_0000.
 *                        Data-bus       (DROM) window base    0x3C00_0000.
 *    - External PSRAM  : also mapped through the cache (not used by the bootloader).
 *    - The application image lives in EXTERNAL flash; writing it goes through the
 *      ROM SPIFlash routines (see esp32s3_rom.h / driver_spiflash_esp32s3.c).
 *
 *  ISA NOTE: ESP32-S3 is XTENSA LX7 (windowed-register ABI), NOT RISC-V. Do NOT
 *  share the RISC-V _start with the ESP32-C3 — see startup_esp32s3.S for the
 *  Xtensa-specific reset path (window init, exception vectors).
 */
#ifndef ESP32S3_REGS_H
#define ESP32S3_REGS_H

#include <stdint.h>

#define REG32(a) (*(volatile uint32_t *)(uintptr_t)(a))

/* ---- Peripheral base addresses (TRM "Peripheral Address Mapping") ---------- */
/* The ESP32-S3 peripheral bus mirrors the ESP32-C3 layout in the 0x6000_0000
 * range; UART0/GPIO/SYSTEM bases below are transcribed from the S3 TRM. */
#define ESP32S3_UART0_BASE   0x60000000u
#define ESP32S3_GPIO_BASE    0x60004000u
#define ESP32S3_IOMUX_BASE   0x60009000u
#define ESP32S3_SYSTEM_BASE  0x600C0000u   /* SYSTEM (clock/peripheral enables)  */
#define ESP32S3_RTCCNTL_BASE 0x60008000u   /* RTC_CNTL (software-reset register)  */

/* ---- SYSTEM: peripheral clock/reset (subset) ------------------------------ */
/* On reset the ROM 1st-stage + 2nd-stage bootloaders have already configured the
 * PLL/clock tree, the SPI flash controller and the MMU/cache before handing us
 * control; we keep clock-init minimal and only enable the UART0 clock. */
#define SYSTEM_PERIP_CLK_EN0_REG  REG32(ESP32S3_SYSTEM_BASE + 0x010u)
#define SYSTEM_PERIP_RST_EN0_REG  REG32(ESP32S3_SYSTEM_BASE + 0x018u)
#define SYSTEM_UART_CLK_EN        (1u << 2)   /* UART0 clock enable bit (TRM)   */

/* ---- UART0 registers (TRM "UART Controller") ------------------------------ */
/* Layout matches the ESP32-C3 UART block (same Espressif IP generation): the
 * 32-bit FIFO register carries data in the low 8 bits; STATUS holds RX/TX FIFO
 * counts. The console UART0 (USB-serial-JTAG aside) is the upload channel here. */
#define UART0_FIFO_REG       REG32(ESP32S3_UART0_BASE + 0x000u)  /* RW data       */
#define UART0_INT_RAW_REG    REG32(ESP32S3_UART0_BASE + 0x004u)
#define UART0_CLKDIV_REG     REG32(ESP32S3_UART0_BASE + 0x014u)  /* baud divider  */
#define UART0_STATUS_REG     REG32(ESP32S3_UART0_BASE + 0x01Cu)
#define UART0_CONF0_REG      REG32(ESP32S3_UART0_BASE + 0x020u)
#define UART0_CLK_CONF_REG   REG32(ESP32S3_UART0_BASE + 0x078u)

/* STATUS_REG bit fields (TRM): RXFIFO_CNT [9:0], TXFIFO_CNT [25:16]. */
#define UART_RXFIFO_CNT_M    0x3FFu
#define UART_RXFIFO_CNT_S    0u
#define UART_TXFIFO_CNT_M    0x3FFu
#define UART_TXFIFO_CNT_S    16u
/* TX FIFO depth is 128 bytes; "tx empty" = TXFIFO_CNT == 0. */
#define UART_TXFIFO_DEPTH    128u

/* ---- GPIO registers (TRM "IO MUX and GPIO Matrix") ------------------------ */
/* ESP32-S3 has 48 GPIOs (GPIO0..48) spanning two 32-bit words; the bootloader
 * status LED uses a pin in the first word (GPIO0..31). */
#define GPIO_OUT_REG         REG32(ESP32S3_GPIO_BASE + 0x004u)   /* output level  */
#define GPIO_OUT_W1TS_REG    REG32(ESP32S3_GPIO_BASE + 0x008u)   /* set bits      */
#define GPIO_OUT_W1TC_REG    REG32(ESP32S3_GPIO_BASE + 0x00Cu)   /* clear bits    */
#define GPIO_ENABLE_W1TS_REG REG32(ESP32S3_GPIO_BASE + 0x024u)   /* drive-enable  */

/* ---- RTC_CNTL: software reset (TRM "Reset and Clock") ---------------------- */
/* RTC_CNTL_OPTION1_REG bit0 = SW_SYS_RST: force a system reset. Offset/bit are
 * best-effort from the TRM and MUST be confirmed before HW use. */
#define RTC_CNTL_OPTION1_REG REG32(ESP32S3_RTCCNTL_BASE + 0x0128u)
#define RTC_CNTL_SW_SYS_RST  (1u << 31)

/* ---- External-flash XIP windows & layout ---------------------------------- */
#define ESP32S3_FLASH_IROM_BASE  0x42000000u   /* instruction-bus flash window  */
#define ESP32S3_FLASH_DROM_BASE  0x3C000000u   /* data-bus flash window         */
#define ESP32S3_FLASH_SIZE       (8u * 1024u * 1024u)  /* typical 8 MB module    */
#define ESP32S3_FLASH_SECTOR     0x1000u        /* 4 KB erase sector (SPI NOR)   */
#define ESP32S3_FLASH_PAGE       256u           /* 256 B program page (SPI NOR)  */

#endif /* ESP32S3_REGS_H */

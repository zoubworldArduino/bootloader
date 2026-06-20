/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file uc3_regs.h
 * \brief MINIMAL, UNVERIFIED AVR32 AT32UC3A register definitions for the bootloader.
 *
 * ⚠️ Placeholder: transcribed from the AT32UC3A datasheet, NOT compile-verified (no
 * avr32-gcc / no Atmel AVR32 headers here). When the AVR32 toolchain + ASF headers are
 * available, DELETE this file and `#include <avr32/io.h>` instead. See README.md.
 */
#ifndef UC3_REGS_H
#define UC3_REGS_H

#include <stdint.h>

#define UC3_REG32(addr)   (*(volatile uint32_t *)(addr))

/* --- USART0 (AT32UC3A @ 0xFFFF1400) -------------------------------------- */
#define UC3_USART0_BASE   0xFFFF1400u
#define UC3_US_CR         UC3_REG32(UC3_USART0_BASE + 0x00)
#define UC3_US_MR         UC3_REG32(UC3_USART0_BASE + 0x04)
#define UC3_US_CSR        UC3_REG32(UC3_USART0_BASE + 0x14)
#define UC3_US_RHR        UC3_REG32(UC3_USART0_BASE + 0x18)
#define UC3_US_THR        UC3_REG32(UC3_USART0_BASE + 0x1C)
#define UC3_US_BRGR       UC3_REG32(UC3_USART0_BASE + 0x20)
#define UC3_US_CSR_RXRDY  (1u << 0)
#define UC3_US_CSR_TXRDY  (1u << 1)
#define UC3_US_CSR_TXEMPTY (1u << 9)
#define UC3_US_CR_RXEN    (1u << 4)
#define UC3_US_CR_TXEN    (1u << 6)
#define UC3_US_MR_8N1     0x000008C0u   /* CHRL=8, PAR=none, normal mode */

/* --- FLASHC (AT32UC3A @ 0xFFFE0000), page = 512 B ------------------------- */
#define UC3_FLASHC_BASE   0xFFFE0000u
#define UC3_FLASH_FCR     UC3_REG32(UC3_FLASHC_BASE + 0x00)
#define UC3_FLASH_FCMD    UC3_REG32(UC3_FLASHC_BASE + 0x04)
#define UC3_FLASH_FSR     UC3_REG32(UC3_FLASHC_BASE + 0x08)
#define UC3_FLASH_FSR_FRDY (1u << 0)
#define UC3_FLASH_FKEY    (0xA5u << 24)
#define UC3_FLASH_CMD_WP  1u            /* write page */
#define UC3_FLASH_CMD_EP  2u            /* erase page */
#define UC3_FLASH_PAGEN(p) (((p) & 0xFFFFu) << 8)
#define UC3_FLASH_PAGE_SIZE 512u
#define UC3_IFLASH_ADDR   0x80000000u
#define UC3_IFLASH_SIZE   (512u * 1024u)

/* --- GPIO (AT32UC3A @ 0xFFFF1000), per-port block of 0x100 ---------------- */
#define UC3_GPIO_BASE     0xFFFF1000u
#define UC3_GPIO_PORT(p)  (UC3_GPIO_BASE + (p) * 0x100u)
#define UC3_GPIO_GPER(p)  UC3_REG32(UC3_GPIO_PORT(p) + 0x00)   /* GPIO enable     */
#define UC3_GPIO_ODER(p)  UC3_REG32(UC3_GPIO_PORT(p) + 0x40)   /* output driver   */
#define UC3_GPIO_OVRS(p)  UC3_REG32(UC3_GPIO_PORT(p) + 0x54)   /* output set      */
#define UC3_GPIO_OVRC(p)  UC3_REG32(UC3_GPIO_PORT(p) + 0x58)   /* output clear    */

#endif /* UC3_REGS_H */

/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file config.h
 * \brief Per-target configuration — SAMV71Q21B (Cortex-M7).
 * Flash 2 MB @ 0x00400000 (NOT 0x0 — SAMV7x maps internal flash at 0x00400000).
 * Bootloader in the boot zone; app after a 16 KB region. SRAM 384 KB @ 0x20400000.
 */
#ifndef BL_CONFIG_H
#define BL_CONFIG_H

#define BL_APP_BASE      0x00404000u   /* 0x00400000 + 16 KB bootloader region */
#define BL_REGION_SIZE   0x00004000u   /* 16 KB */

#define BL_UART_MCK      12000000u     /* MCK = 12 MHz fast RC (set in hal_clock_init) */
#define BL_UART_BAUD     57600u        /* accurate divisor at 12 MHz (BRGR=13) */

#endif /* BL_CONFIG_H */

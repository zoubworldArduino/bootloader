/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file samv71q21b.h
 * \brief Minimal CMSIS-style device header for ATSAMV71Q21B (Cortex-M7, ARMv7E-M).
 *
 * Hand-written, self-contained (like rp2040_regs.h / esp32c3_regs.h / gd32vf103.h):
 * it declares only the peripherals the bootloader touches — EEFC, UART, PIO, PMC,
 * WDT, RSTC — plus the Cortex-M7 core via core_cm7.h. The peripheral IP is the same
 * Atmel/Microchip blocks as the SAM3X (EEFC, UART, PIO, PMC), so register layouts
 * and bit names are reused verbatim; only base addresses, the flash map and the page
 * size (512 B) differ. This keeps the port toolchain-verifiable without vendoring the
 * full Microchip CMSIS pack.
 */
#ifndef _SAMV71Q21B_
#define _SAMV71Q21B_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

#ifndef __cplusplus
typedef volatile const uint32_t RoReg;   /**< Read only  32-bit register */
#else
typedef volatile       uint32_t RoReg;
#endif
typedef volatile       uint32_t WoReg;   /**< Write only 32-bit register */
typedef volatile       uint32_t RwReg;   /**< Read-Write 32-bit register */

/* ------------------------------------------------------------------------- */
/*  Cortex-M7 core configuration + IRQ numbers (subset)                      */
/* ------------------------------------------------------------------------- */
#define __CM7_REV               0x0000U  /**< Core revision r0p0 */
#define __MPU_PRESENT           1U
#define __ICACHE_PRESENT        1U
#define __DCACHE_PRESENT        1U
#define __DTCM_PRESENT          1U
#define __NVIC_PRIO_BITS        3U
#define __Vendor_SysTickConfig  0U
#define __FPU_PRESENT           1U

typedef enum IRQn
{
  /* Cortex-M7 processor exceptions */
  NonMaskableInt_IRQn   = -14,
  MemoryManagement_IRQn = -12,
  BusFault_IRQn         = -11,
  UsageFault_IRQn       = -10,
  SVCall_IRQn           = -5,
  DebugMonitor_IRQn     = -4,
  PendSV_IRQn           = -2,
  SysTick_IRQn          = -1,
  /* SAMV71 peripheral interrupts (subset used by the bootloader) */
  SUPC_IRQn             =  0,
  RSTC_IRQn             =  1,
  RTC_IRQn              =  2,
  RTT_IRQn              =  3,
  WDT_IRQn              =  4,
  PMC_IRQn              =  5,
  EFC_IRQn              =  6,
  UART0_IRQn            =  7,
  UART1_IRQn            =  8,
  PIOA_IRQn             = 10,
  PIOB_IRQn             = 11,
  PIOC_IRQn             = 12,
  PIOD_IRQn             = 16,
  PERIPH_COUNT_IRQn     = 74
} IRQn_Type;

#include "core_cm7.h"

/* ------------------------------------------------------------------------- */
/*  Peripheral register structures (Atmel IP shared with SAM3X)              */
/* ------------------------------------------------------------------------- */

/* Enhanced Embedded Flash Controller — single instance on SAMV71. */
typedef struct {
  RwReg EEFC_FMR;   /**< 0x00 Flash Mode Register */
  WoReg EEFC_FCR;   /**< 0x04 Flash Command Register */
  RoReg EEFC_FSR;   /**< 0x08 Flash Status Register */
  RoReg EEFC_FRR;   /**< 0x0C Flash Result Register */
} Efc;

/* Universal Asynchronous Receiver Transmitter. */
typedef struct {
  WoReg UART_CR;    /**< 0x00 Control Register */
  RwReg UART_MR;    /**< 0x04 Mode Register */
  WoReg UART_IER;   /**< 0x08 Interrupt Enable */
  WoReg UART_IDR;   /**< 0x0C Interrupt Disable */
  RoReg UART_IMR;   /**< 0x10 Interrupt Mask */
  RoReg UART_SR;    /**< 0x14 Status Register */
  RoReg UART_RHR;   /**< 0x18 Receive Holding */
  WoReg UART_THR;   /**< 0x1C Transmit Holding */
  RwReg UART_BRGR;  /**< 0x20 Baud Rate Generator */
} Uart;

/* Parallel Input/Output Controller (truncated to the registers we use). */
typedef struct {
  WoReg PIO_PER;    /**< 0x00 PIO Enable */
  WoReg PIO_PDR;    /**< 0x04 PIO Disable */
  RoReg PIO_PSR;    /**< 0x08 PIO Status */
  RoReg Reserved1[1];
  WoReg PIO_OER;    /**< 0x10 Output Enable */
  WoReg PIO_ODR;    /**< 0x14 Output Disable */
  RoReg PIO_OSR;    /**< 0x18 Output Status */
  RoReg Reserved2[1];
  WoReg PIO_IFER;   /**< 0x20 */
  WoReg PIO_IFDR;   /**< 0x24 */
  RoReg PIO_IFSR;   /**< 0x28 */
  RoReg Reserved3[1];
  WoReg PIO_SODR;   /**< 0x30 Set Output Data */
  WoReg PIO_CODR;   /**< 0x34 Clear Output Data */
  RwReg PIO_ODSR;   /**< 0x38 Output Data Status */
  RoReg PIO_PDSR;   /**< 0x3C Pin Data Status */
  WoReg PIO_IER;    /**< 0x40 */
  WoReg PIO_IDR;    /**< 0x44 */
  RoReg PIO_IMR;    /**< 0x48 */
  RoReg PIO_ISR;    /**< 0x4C */
  WoReg PIO_MDER;   /**< 0x50 */
  WoReg PIO_MDDR;   /**< 0x54 */
  RoReg PIO_MDSR;   /**< 0x58 */
  RoReg Reserved4[1];
  WoReg PIO_PUDR;   /**< 0x60 Pull-up Disable */
  WoReg PIO_PUER;   /**< 0x64 Pull-up Enable */
  RoReg PIO_PUSR;   /**< 0x68 */
  RoReg Reserved5[1];
  RwReg PIO_ABCDSR[2]; /**< 0x70/0x74 Peripheral ABCD Select (SAMV71: 2 regs vs SAM3X ABSR) */
} Pio;

/* Power Management Controller (truncated). */
typedef struct {
  WoReg PMC_SCER;   /**< 0x00 System Clock Enable */
  WoReg PMC_SCDR;   /**< 0x04 System Clock Disable */
  RoReg PMC_SCSR;   /**< 0x08 System Clock Status */
  RoReg Reserved1[1];
  WoReg PMC_PCER0;  /**< 0x10 Peripheral Clock Enable 0 */
  WoReg PMC_PCDR0;  /**< 0x14 Peripheral Clock Disable 0 */
  RoReg PMC_PCSR0;  /**< 0x18 Peripheral Clock Status 0 */
  RwReg CKGR_UCKR;  /**< 0x1C UTMI Clock */
  RwReg CKGR_MOR;   /**< 0x20 Main Oscillator */
  RwReg CKGR_MCFR;  /**< 0x24 Main Clock Frequency */
  RwReg CKGR_PLLAR; /**< 0x28 PLLA */
  RoReg Reserved2[1];
  RwReg PMC_MCKR;   /**< 0x30 Master Clock */
  RoReg Reserved3[1];
  RwReg PMC_USB;    /**< 0x38 USB Clock */
  RoReg Reserved4[1];
  RwReg PMC_PCK[8]; /**< 0x40..0x5C Programmable Clock */
  WoReg PMC_IER;    /**< 0x60 */
  WoReg PMC_IDR;    /**< 0x64 */
  RoReg PMC_SR;     /**< 0x68 Status Register */
} Pmc;

/* Watchdog Timer. */
typedef struct {
  WoReg WDT_CR;     /**< 0x00 Control */
  RwReg WDT_MR;     /**< 0x04 Mode */
  RoReg WDT_SR;     /**< 0x08 Status */
} Wdt;

/* Reset Controller. */
typedef struct {
  WoReg RSTC_CR;    /**< 0x00 Control */
  RoReg RSTC_SR;    /**< 0x04 Status */
  RwReg RSTC_MR;    /**< 0x08 Mode */
} Rstc;

/* ------------------------------------------------------------------------- */
/*  Bitfield definitions (identical IP to SAM3X)                             */
/* ------------------------------------------------------------------------- */
/* EEFC */
#define EEFC_FMR_FWS_Pos     8
#define EEFC_FMR_FWS_Msk     (0xfu << EEFC_FMR_FWS_Pos)
#define EEFC_FMR_FWS(v)      ((EEFC_FMR_FWS_Msk & ((v) << EEFC_FMR_FWS_Pos)))
#define EEFC_FCR_FCMD_Pos    0
#define EEFC_FCR_FCMD_Msk    (0xffu << EEFC_FCR_FCMD_Pos)
#define EEFC_FCR_FCMD(v)     ((EEFC_FCR_FCMD_Msk & ((v) << EEFC_FCR_FCMD_Pos)))
#define EEFC_FCR_FARG_Pos    8
#define EEFC_FCR_FARG_Msk    (0xffffu << EEFC_FCR_FARG_Pos)
#define EEFC_FCR_FARG(v)     ((EEFC_FCR_FARG_Msk & ((v) << EEFC_FCR_FARG_Pos)))
#define EEFC_FCR_FKEY_Pos    24
#define EEFC_FCR_FKEY_Msk    (0xffu << EEFC_FCR_FKEY_Pos)
#define EEFC_FCR_FKEY(v)     ((EEFC_FCR_FKEY_Msk & ((v) << EEFC_FCR_FKEY_Pos)))
#define EEFC_FCR_FKEY_PASSWD (0x5Au << EEFC_FCR_FKEY_Pos)
#define EEFC_FSR_FRDY        (0x1u << 0)
#define EEFC_FSR_FCMDE       (0x1u << 1)
#define EEFC_FSR_FLOCKE      (0x1u << 2)

/* UART */
#define UART_CR_RSTRX        (0x1u << 2)
#define UART_CR_RSTTX        (0x1u << 3)
#define UART_CR_RXEN         (0x1u << 4)
#define UART_CR_RXDIS        (0x1u << 5)
#define UART_CR_TXEN         (0x1u << 6)
#define UART_CR_TXDIS        (0x1u << 7)
#define UART_CR_RSTSTA       (0x1u << 8)
#define UART_MR_PAR_NO       (0x4u << 9)
#define UART_SR_RXRDY        (0x1u << 0)
#define UART_SR_TXRDY        (0x1u << 1)
#define UART_SR_TXEMPTY      (0x1u << 9)
#define UART_BRGR_CD_Pos     0
#define UART_BRGR_CD_Msk     (0xffffu << UART_BRGR_CD_Pos)
#define UART_BRGR_CD(v)      ((UART_BRGR_CD_Msk & ((v) << UART_BRGR_CD_Pos)))

/* WDT */
#define WDT_MR_WDDIS         (0x1u << 15)

/* PMC */
#define CKGR_MOR_KEY_Pos     16
#define CKGR_MOR_KEY(v)      (((v) << CKGR_MOR_KEY_Pos) & (0xffu << CKGR_MOR_KEY_Pos))
#define CKGR_MOR_KEY_PASSWD  (0x37u << CKGR_MOR_KEY_Pos)
#define CKGR_MOR_MOSCRCEN    (0x1u << 3)
#define CKGR_MOR_MOSCRCF_Pos 4
#define CKGR_MOR_MOSCRCF_12_MHz (0x2u << CKGR_MOR_MOSCRCF_Pos)
#define CKGR_MOR_MOSCSEL     (0x1u << 24)
#define PMC_MCKR_CSS_Pos     0
#define PMC_MCKR_CSS_Msk     (0x3u << PMC_MCKR_CSS_Pos)
#define PMC_MCKR_CSS_MAIN_CLK (0x1u << 0)
#define PMC_SR_MOSCRCS       (0x1u << 17)
#define PMC_SR_MCKRDY        (0x1u << 3)

/* RSTC */
#define RSTC_CR_PROCRST      (0x1u << 0)
#define RSTC_CR_KEY_PASSWD   (0xA5u << 24)

/* ------------------------------------------------------------------------- */
/*  Peripheral base addresses (SAMV71)                                       */
/* ------------------------------------------------------------------------- */
#define PMC    ((Pmc  *)0x400E0600U)
#define UART0  ((Uart *)0x400E0800U)
#define EEFC   ((Efc  *)0x400E0C00U)   /**< single EEFC on SAMV71 */
#define PIOA   ((Pio  *)0x400E0E00U)
#define PIOB   ((Pio  *)0x400E1000U)
#define PIOC   ((Pio  *)0x400E1200U)
#define PIOD   ((Pio  *)0x400E1400U)
#define RSTC   ((Rstc *)0x400E1800U)
#define WDT    ((Wdt  *)0x400E1850U)

/* ------------------------------------------------------------------------- */
/*  Peripheral IDs (for PMC_PCER0) and PIO line masks                        */
/* ------------------------------------------------------------------------- */
#define ID_UART0  ( 7)
#define ID_PIOA   (10)
#define ID_PIOB   (11)
#define ID_PIOC   (12)
#define ID_PIOD   (16)

#define PIO_PA9   (0x1u <<  9)   /**< UART0 URXD0 (peripheral A) */
#define PIO_PA10  (0x1u << 10)   /**< UART0 UTXD0 (peripheral A) */
#define PIO_PA23  (0x1u << 23)   /**< on-board LED candidate */

/* ------------------------------------------------------------------------- */
/*  Internal flash memory map (SAMV71Q21: 2 MB @ 0x00400000, 512 B page)     */
/* ------------------------------------------------------------------------- */
#define IFLASH_ADDR        (0x00400000u)
#define IFLASH_SIZE        (0x00200000u)   /**< 2 MB */
#define IFLASH_PAGE_SIZE   (512u)
#define IFLASH_NB_OF_PAGES (4096u)

#define IRAM_ADDR          (0x20400000u)
#define IRAM_SIZE          (0x00060000u)   /**< 384 KB SRAM */

#ifdef __cplusplus
}
#endif

#endif /* _SAMV71Q21B_ */

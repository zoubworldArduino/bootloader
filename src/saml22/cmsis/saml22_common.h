/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file saml22_common.h
 * \brief Shared SAML22 CMSIS prologue (Cortex-M0+ low-power, 64-pin J-package).
 *
 * The SAML22 carries the SAME Atmel peripheral IP versions as the SAML21 — SERCOM
 * U2201, NVMCTRL U2207, PORT U2210, OSCCTRL/OSC16M, GCLK (PCHCTRL) and MCLK — with
 * BIT-IDENTICAL register field layouts. Only the peripheral base addresses, the
 * SERCOM GCLK IDs and the SERCOM instance count (J-package has SERCOM0..3, not 0..5)
 * differ. We therefore REUSE the SAML21 vendored union register-field headers
 * (the component headers provide the struct typedefs Sercom/Nvmctrl/Port/Gclk/Mclk/
 * Oscctrl and the _Pos/_Msk/_V/(value) field macros) and only carry the base-address
 * map + GCLK IDs here, in per-flash-size device headers. The SAML21 component headers
 * are reachable via -Isrc/saml21/cmsis on the SAML22 targets.
 *
 * Note: the only SAML22 CMSIS distributed by Microchip (MPLAB X DFP) uses the modern
 * "flat" style (sercom_registers_t, _Pos/_Msk only, no .reg/.bit unions), which is
 * INCOMPATIBLE with the union-style SAMD/SAML21 drivers this bootloader reuses. The
 * older union-style SAML22 header was never published (cmsis-header-sam has no
 * saml22). We bridge the gap by reusing the register-identical SAML21 union headers
 * and supplying the SAML22 base map, so the U2201/U2207/U2210 drivers compile and run
 * unchanged.
 */
#ifndef SAML22_COMMON_H
#define SAML22_COMMON_H

#ifdef __cplusplus
extern "C" {
#endif

#if !(defined(__ASSEMBLY__) || defined(__IAR_SYSTEMS_ASM__))
#include <stdint.h>
#ifndef __cplusplus
typedef volatile const uint32_t RoReg;   /**< Read only 32-bit register  */
typedef volatile const uint16_t RoReg16; /**< Read only 16-bit register  */
typedef volatile const uint8_t  RoReg8;  /**< Read only  8-bit register  */
#else
typedef volatile       uint32_t RoReg;
typedef volatile       uint16_t RoReg16;
typedef volatile       uint8_t  RoReg8;
#endif
typedef volatile       uint32_t WoReg;
typedef volatile       uint16_t WoReg16;
typedef volatile       uint8_t  WoReg8;
typedef volatile       uint32_t RwReg;
typedef volatile       uint16_t RwReg16;
typedef volatile       uint8_t  RwReg8;
#endif

#if !defined(SKIP_INTEGER_LITERALS)
#if defined(_U_) || defined(_L_) || defined(_UL_)
  #error "Integer Literals macros already defined elsewhere"
#endif
#if !(defined(__ASSEMBLY__) || defined(__IAR_SYSTEMS_ASM__))
#define _U_(x)   x ## U
#define _L_(x)   x ## L
#define _UL_(x)  x ## UL
#else
#define _U_(x)   x
#define _L_(x)   x
#define _UL_(x)  x
#endif
#endif /* SKIP_INTEGER_LITERALS */

/** Interrupt Number Definition (Cortex-M0+; SAML22 J-package). */
typedef enum IRQn
{
  NonMaskableInt_IRQn = -14,
  HardFault_IRQn      = -13,
  SVCall_IRQn         =  -5,
  PendSV_IRQn         =  -2,
  SysTick_IRQn        =  -1,
  SYSTEM_IRQn         =   0,
  WDT_IRQn            =   1,
  RTC_IRQn            =   2,
  EIC_IRQn            =   3,
  NVMCTRL_IRQn        =   4,
  DMAC_IRQn           =   5,
  USB_IRQn            =   6,
  EVSYS_IRQn          =   7,
  SERCOM0_IRQn        =   8,
  SERCOM1_IRQn        =   9,
  SERCOM2_IRQn        =  10,
  SERCOM3_IRQn        =  11,
  TCC0_IRQn           =  12,
  TC0_IRQn            =  13,
  TC1_IRQn            =  14,
  TC2_IRQn            =  15,
  TC3_IRQn            =  16,
  ADC_IRQn            =  17,
  AC_IRQn             =  18,
  PTC_IRQn            =  19,
  SLCD_IRQn           =  20,
  AES_IRQn            =  21,
  TRNG_IRQn           =  22,
  PERIPH_COUNT_IRQn   =  24
} IRQn_Type;

/* CMSIS-Core (Cortex-M0+) configuration — required before <core_cm0plus.h>. */
#define __CM0PLUS_REV          1   /*!< Core revision r0p1                     */
#define __MPU_PRESENT          0   /*!< MPU present or not                     */
#define __NVIC_PRIO_BITS       2   /*!< Number of bits used for Priority Levels*/
#define __VTOR_PRESENT         1   /*!< VTOR present or not                    */
#define __Vendor_SysTickConfig 0   /*!< Set to 1 if a custom SysTick is used   */

#include <core_cm0plus.h>
#if !defined DONT_USE_CMSIS_INIT
#include "system_saml22.h"
#endif

/* ----- Register field definitions: reuse the SAML21 union headers verbatim ----- *
 * (bit-identical IP). These provide the Sercom/Nvmctrl/Port/Gclk/Mclk/Oscctrl/...  *
 * struct typedefs and every *_Pos/_Msk/_V/(value) macro the drivers reference.     *
 * Reachable through -Isrc/saml21/cmsis on the SAML22 build targets.                */
#include "component/ac.h"
#include "component/adc.h"
#include "component/aes.h"
#include "component/ccl.h"
#include "component/dac.h"
#include "component/dmac.h"
#include "component/dsu.h"
#include "component/eic.h"
#include "component/evsys.h"
#include "component/gclk.h"
#include "component/mclk.h"
#include "component/nvmctrl.h"
#include "component/oscctrl.h"
#include "component/osc32kctrl.h"
#include "component/pac.h"
#include "component/pm.h"
#include "component/port.h"
#include "component/rstc.h"
#include "component/rtc.h"
#include "component/sercom.h"
#include "component/supc.h"
#include "component/tc.h"
#include "component/tcc.h"
#include "component/trng.h"
#include "component/usb.h"
#include "component/wdt.h"

/* --------------------- SAML22 peripheral base address map --------------------- *
 * Addresses taken from the Microchip SAML22 DFP (MPLAB X). These DIFFER from the   *
 * SAML21 map, so they are spelled out here rather than reused.                     */
#define PAC        ((Pac        *)0x40000000UL)
#define PM         ((Pm         *)0x40000400UL)
#define MCLK       ((Mclk       *)0x40000800UL)
#define RSTC       ((Rstc       *)0x40000C00UL)
#define OSCCTRL    ((Oscctrl    *)0x40001000UL)
#define OSC32KCTRL ((Osc32kctrl *)0x40001400UL)
#define SUPC       ((Supc       *)0x40001800UL)
#define GCLK       ((Gclk       *)0x40001C00UL)
#define WDT        ((Wdt        *)0x40002000UL)
#define RTC        ((Rtc        *)0x40002400UL)
#define EIC        ((Eic        *)0x40002800UL)
#define DSU        ((Dsu        *)0x41002000UL)
#define NVMCTRL    ((Nvmctrl    *)0x41004000UL)
#define PORT       ((Port       *)0x41006000UL)
#define DMAC       ((Dmac       *)0x41008000UL)
#define SERCOM0    ((Sercom     *)0x42000400UL)
#define SERCOM1    ((Sercom     *)0x42000800UL)
#define SERCOM2    ((Sercom     *)0x42000C00UL)
#define SERCOM3    ((Sercom     *)0x42001000UL)

/* PORT IOBUS alias (single-cycle GPIO), same offset relation as the SAML21. */
#define PORT_IOBUS ((Port       *)0x60000000UL)

/* SERCOM generic-clock (core) IDs — SAML22 numbering (16..19). */
#define SERCOM0_GCLK_ID_CORE  16
#define SERCOM1_GCLK_ID_CORE  17
#define SERCOM2_GCLK_ID_CORE  18
#define SERCOM3_GCLK_ID_CORE  19

#ifdef __cplusplus
}
#endif

#endif /* SAML22_COMMON_H */

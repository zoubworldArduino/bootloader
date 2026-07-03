/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file mcu.h
 * \brief Device-header selector. The build passes the part define and the device
 *        CMSIS include path (config/targets/<name>.mk); drivers include this, never
 *        a part-specific header, so an IP-version driver compiles unchanged across
 *        every CPU carrying that IP version (e.g. SAMD20/SAMD21 share SERCOM U2201).
 */
#ifndef MCU_H
#define MCU_H

#if   defined(__SAMD20J18__)
#  include "samd20j18.h"
#elif defined(__SAMD21G18A__)
#  include "samd21g18a.h"
#elif defined(__SAMC21G18A__)
#  include "samc21g18a.h"        /* Cortex-M0+, newer-gen GCLK/OSCCTRL, CAN, 5 V */
#elif defined(__SAM3X8E__)
#  include "sam3x8e.h"           /* Cortex-M3 (ARMv7-M), EEFC flash, UART/PIO/PMC */
#elif defined(__EFM32GG990F1024__)
#  include "efm32gg_regs.h"      /* Silicon Labs / Energy Micro "Giant Gecko" Cortex-M3, MSC flash, USART/UART — new ARM vendor */
#elif defined(__SAMV71Q21B__)
#  include "samv71q21b.h"        /* Cortex-M7 (ARMv7E-M), single EEFC @0x400000, SAM-style UART/PIO/PMC */
#elif defined(__SAME51J20A__)
#  include "same51j20a.h"        /* Cortex-M4F, SERCOM family, NVMCTRL U2409 (block/quad) */
#elif defined(__SAME54P20A__)
#  include "same54p20a.h"        /* Cortex-M4F, near-clone of SAME51: SERCOM0..7, NVMCTRL U2409 */
#elif defined(__SAME53J20A__) || defined(__SAME53J19A__) || defined(__SAME53J18A__)
#  include "sam.h"               /* Cortex-M4F, EXACT sibling of SAME51 (SERCOM0..5, NVMCTRL U2409); CMSIS re-includes the SAME51 device header */
#elif defined(__SAML21J18B__)
#  include "saml21j18b.h"        /* Cortex-M0+ low-power, OSC16M, reuses NVMCTRL U2207 */
#elif defined(__SAML22J18A__) || defined(__SAML22J17A__) || defined(__SAML22J16A__)
#  include "sam.h"               /* Cortex-M0+ low-power SLCD cousin of SAML21 (SERCOM0..3, NVMCTRL U2207, OSC16M); CMSIS reuses the SAML21 union register-field headers */
#elif defined(__SAML11E16A__)
#  include "saml11_regs.h"       /* Microchip SAML11 Cortex-M23 (ARMv8-M baseline, TrustZone); hand-written FLAT header (no DFP), NVMCTRL U2802, SERCOM/PORT SAML21-family */
#elif defined(CPU_MK64FN1M0VLL12) || defined(__MK64F12__)
#  include "MK64F12.h"           /* NXP/Freescale Kinetis Cortex-M4F, FTFE flash, MCG */
#elif defined(CPU_MK66FN2M0VMD18) || defined(CPU_MK66FN2M0VLQ18) || defined(CPU_MK66FX1M0VMD18) || defined(CPU_MK66FX1M0VLQ18) || defined(__MK66F18__)
#  include "MK66F18.h"           /* Kinetis MK66 sibling of MK64: same FTFE flash IP, 2 MB */
#elif defined(STM32F405xx) || defined(STM32F407xx) || defined(STM32F4)
#  include "stm32f4xx.h"         /* STMicroelectronics Cortex-M4, FPEC flash, USART */
#elif defined(__STM32F103xB__) || defined(STM32F103xB) || defined(__STM32F103__)
#  include "stm32f103_regs.h"    /* STMicroelectronics Cortex-M3, F1 FPEC flash (1KB page, half-word), USART1 — 2nd ST family */
#elif defined(__STM32G431__) || defined(STM32G431xx)
#  include "stm32g431_regs.h"    /* STMicroelectronics Cortex-M4F, G4 FPEC flash (2KB page via CR.PNB, double-word program), USART2 — 3rd ST family */
#elif defined(__NRF52840__)
#  include "nrf52840_regs.h"     /* Nordic Semiconductor Cortex-M4F, NVMC flash, legacy UART0 — 5th ARM vendor */
#elif defined(__TM4C123GH6PM__)
#  include "tm4c123_regs.h"      /* Texas Instruments Tiva C Cortex-M4F, TI FMA/FMD/FMC flash, PL011 UART0 — new ARM vendor (TI) */
#elif defined(__RA4M1__) || defined(__R7FA4M1AB__)
#  include "ra4m1_regs.h"        /* Renesas RA4M1 (R7FA4M1AB) Cortex-M4F, FACI/FCU code-flash, SCI2 UART — new ARM vendor (Renesas); Arduino UNO R4 MCU */
#elif defined(__RP2040__)
#  include "rp2040_regs.h"       /* Raspberry Pi RP2040 Cortex-M0+, XIP QSPI flash, PL011 UART, ROM-function self-program */
#elif defined(__AVR32DU32__)
#  include "avr32du32.h"         /* modern AVR Dx (AVRxt, USB); shim predates avr-libc */
#elif defined(__AVR__)
#  include <avr/io.h>            /* 8-bit AVR (different ISA: Harvard, no VTOR) */
#elif defined(__ESP32__)
#  include "esp32_regs.h"        /* Espressif Xtensa LX6 dual-core (original ESP32), external XIP SPI flash (NOT RISC-V) */
#elif defined(__ESP32C3__)
#  include "esp32c3_regs.h"      /* Espressif RISC-V RV32IMC, external XIP SPI flash */
#elif defined(__ESP32S3__)
#  include "esp32s3_regs.h"      /* Espressif Xtensa LX7 dual-core, external XIP SPI flash (NOT RISC-V) */
#elif defined(__CH32V307__)
#  include "ch32v307_regs.h"     /* WCH RISC-V RV32IMAFC (Qingke V4F), STM32F1-clone USART/FPEC flash */
#elif defined(__riscv)
#  include "gd32vf103.h"         /* RISC-V RV32IMAC (5th ISA: Bumblebee/Nuclei core) */
#elif defined(__PIC18F46K50__) || defined(_18F46K50) || defined(__PIC18F45K50__) || defined(_18F45K50)
#  include "pic18f46k50_regs.h"  /* Microchip PIC18 (8-bit Harvard): table-engine flash, EECON, EUSART — XC8 toolchain. 45K50 = DFP-present sibling of 46K50, identical IP; header is part-agnostic under <xc.h> */
#elif defined(__PIC18F24K40__) || defined(__PIC18F25K40__) || defined(__PIC18F26K40__) || defined(__PIC18F27K40__) || \
      defined(__PIC18F24K42__) || defined(__PIC18F25K42__) || defined(__PIC18F26K42__) || defined(__PIC18F27K42__) || \
      defined(__PIC18F24Q10__) || defined(__PIC18F25Q10__) || defined(__PIC18F26Q10__) || defined(__PIC18F27Q10__) || \
      defined(__PIC18F25Q43__) || defined(__PIC18F26Q43__) || defined(__PIC18F27Q43__) || \
      defined(__PIC18LF24K40__) || defined(__PIC18LF25K40__) || defined(__PIC18LF26K40__) || defined(__PIC18LF27K40__) || \
      defined(__PIC18LF24K42__) || defined(__PIC18LF25K42__) || defined(__PIC18LF26K42__) || defined(__PIC18LF27K42__) || \
      defined(__PIC18LF24Q10__) || defined(__PIC18LF25Q10__) || defined(__PIC18LF26Q10__) || defined(__PIC18LF27Q10__) || \
      defined(__PIC18LF25Q43__) || defined(__PIC18LF26Q43__) || defined(__PIC18LF27Q43__) || \
      defined(__PIC18F65K40__) || defined(__PIC18F66K40__) || defined(__PIC18F67K40__) || \
      defined(__PIC18F65K22__) || defined(__PIC18F66K22__) || defined(__PIC18F67K22__) || \
      defined(__PIC18F65K80__) || defined(__PIC18F66K80__) || \
      defined(__PIC18F65K90__) || defined(__PIC18F66K90__) || defined(__PIC18F67K90__) || \
      defined(__PIC18F65J10__) || defined(__PIC18F66J10__) || defined(__PIC18F67J10__) || \
      defined(__PIC18F65J50__) || defined(__PIC18F66J50__) || defined(__PIC18F67J50__) || \
      defined(__PIC18F6520__) || defined(__PIC18F6525__) || defined(__PIC18F6620__) || \
      defined(__PIC18F6621__) || defined(__PIC18F6622__) || defined(__PIC18F6720__) || \
      defined(__PIC18F6722__) || defined(__PIC18F8520__) || defined(__PIC18F8620__) || defined(__PIC18F8720__)
#  include "pic18_modern_regs.h"  /* Microchip multi-family PIC18 (8-bit Harvard) under one parametric header. MODERN NVM controllers: K40/K42 = TBL latches + NVMCON1{NVMREG}/NVMCON2; Q10 = NVMADR/NVMDAT word + NVMCON0/1/2 (SEC*); Q43 = NVMCON1.NVMCMD + NVMLOCK + NVMCON0.GO; serial = EUSART1+PPS (K40/Q10) or U1 UART+PPS (K42/Q43). HIGH-PIN CLASSIC-EECON (K22/K80/K90, 64/80-pin) + LEGACY 65xx/8xxx = EECON1/EECON2 table engine, fixed-pin suffix-1 EUSART1 (RCSTA1/TXSTA1/BAUDCON1...). J-series (65/66/67 J10/J50) = self-write flash, NO EEPROM, EECON1 without EEPGD (engine flag PIC18_NVM_J), 1 KB erase / 64 B write, config words in top of flash. XC8 toolchain; per-family #if engine/serial select under <xc.h>. SKIP: PIC18F6410 (no EECON self-program engine), PIC18F67K80 (absent from DFP). */
#elif defined(__PIC16F18446__) || defined(__PIC16F13145__) || defined(__PIC16F17146__) || \
      defined(__PIC16F18176__) || defined(__PIC16F15244__) || defined(__PIC16F19176__) || \
      defined(__PIC16F1459__) || defined(__PIC16LF19176__) || \
      defined(__PIC16F1619__) || defined(__PIC16LF1619__) || \
      defined(__PIC16F1719__) || defined(__PIC16LF1719__) || \
      defined(__PIC16F1708__) || defined(__PIC16LF1708__) || \
      defined(__PIC16F1718__) || defined(__PIC16LF1718__) || \
      defined(__PIC16F1768__) || defined(__PIC16LF1768__) || \
      defined(__PIC16F18326__) || defined(__PIC16LF18326__) || \
      defined(__PIC16F18444__) || defined(__PIC16LF18444__) || \
      defined(__PIC16F18877__) || defined(__PIC16LF18877__) || \
      defined(__PIC16F19195__) || defined(__PIC16LF19195__) || \
      defined(__PIC16F19196__) || defined(__PIC16LF19196__) || \
      defined(__PIC16F19197__) || defined(__PIC16LF19197__) || \
      defined(__PIC16F1938__)  || defined(__PIC16F1939__) || \
      defined(__PIC16F1946__)  || defined(__PIC16F1947__) || \
      defined(__PIC12LF1840__) || defined(__PIC12F1840__) || \
      defined(__PIC16F1454__) || defined(__PIC16F1455__) || \
      defined(__PIC16F1509__) || \
      defined(__PIC16F1516__) || defined(__PIC16F1517__) || \
      defined(__PIC16F1526__) || defined(__PIC16F1527__) || \
      defined(__PIC16F15214__) || defined(__PIC16F15224__) || \
      defined(__PIC16F15324__) || defined(__PIC16F15344__) || \
      defined(__PIC16F15345__) || defined(__PIC16F15354__) || defined(__PIC16F15355__) || \
      defined(__PIC16F1574__) || defined(__PIC16F1575__) || \
      defined(__PIC16F1614__) || defined(__PIC16F1615__) || \
      defined(__PIC16F1704__) || defined(__PIC16F1705__) || defined(__PIC16F1709__) || \
      defined(__PIC16F1713__) || defined(__PIC16F1717__) || \
      defined(__PIC16F1764__) || defined(__PIC16F1765__) || defined(__PIC16F1769__) || \
      defined(__PIC16F1773__) || defined(__PIC16F1776__) || defined(__PIC16F1777__) || \
      defined(__PIC16F18324__) || defined(__PIC16F18325__) || \
      defined(__PIC16F18344__) || defined(__PIC16F18345__) || defined(__PIC16F18346__) || \
      defined(__PIC16F18424__) || defined(__PIC16F18425__) || defined(__PIC16F18445__) || \
      defined(__PIC16F18854__) || defined(__PIC16F18855__) || defined(__PIC16F18857__) || \
      defined(__PIC16F18875__) || defined(__PIC16F18876__) || \
      defined(__PIC16F19155__) || defined(__PIC16F19156__) || defined(__PIC16F19175__) || \
      defined(__PIC16F19185__) || defined(__PIC16F19186__)
#  include "pic16f1_regs.h"      /* Microchip PIC16F1xxxx enhanced mid-range (8-bit, 14-bit program word): NVMCON row-erase/LWLO self-program, EUSART1 (RC1STA/TX1STA/SP1BRGL), PPS pin-mux — XC8 toolchain; header is part-agnostic under <xc.h> with a per-part UART-flag/PPS switch */
#elif defined(__dsPIC33CH__) || defined(__dsPIC33CH512MP508__) || \
      defined(__dsPIC33CH512MP505__) || \
      defined(__dsPIC33CH128MP506__) || defined(__dsPIC33CH128MP508__) || \
      defined(__dsPIC33CH64MP202__) || defined(__dsPIC33CH128MP202__)
#  include "dspic33ch_regs.h"    /* Microchip 16-bit DSC (6th ISA family: dsPIC), NVMCON flash; XC16: <xc.h>. Master-core IP shared across the 33CH512/128 MP50x siblings (512MP508/505, 128MP506/508) — only flash/RAM size + pin count differ; same regs/drivers. The single-master 33CH64/128MP202 (no slave) reuse this same master-core port (src/dspic). Note: no 512MP503 part exists (503 = 64/128 KB only). */
#elif defined(__dsPIC33F__) || \
      defined(__dsPIC33FJ64GP706__)  || defined(__dsPIC33FJ128GP706__) || \
      defined(__dsPIC33FJ64MC706__)  || defined(__dsPIC33FJ128MC706__)
#  include "dspic33f_regs.h"     /* Microchip dsPIC33F "FJ" (original dsPIC33F core, 16-bit DSC). Classic flash model: NO NVMADR regs — TBLPAG + TBLWT write latches drive NVMCON (XC16 __builtin_tblwtl/h + __builtin_write_NVM); classic UART1. GP706 (general) and MC706 (motor-control) share the bootloader path: same regs/drivers, only motor peripherals + total flash differ. REAL build: scripts/build_xc_dspic33f.sh (XC16 v2.10 free). No 256GP706/256MC706 part (256 KB = 80-pin 710 only). */
#elif defined(__dsPIC33E__) || \
      defined(__dsPIC33EP256MU806__) || defined(__dsPIC33EP512GP806__) || \
      defined(__dsPIC33EP256MC506__) || defined(__dsPIC33EP512MC806__)
#  include "dspic33e_regs.h"     /* Microchip dsPIC33E "EP" (enhanced dsPIC33E core, 16-bit DSC). Hybrid flash model: NVMADR/NVMADRU select the destination, row data via the TBLWT write latches (no NVMSRCADR); classic UART1. MU(USB)/GP(general)/MC(motor) variants share the bootloader path. REAL build: scripts/build_xc_dspic33e.sh (XC16 v2.10 free). NOTE: 33EP parts emit benign device-inherent "extended pointer" diagnostics from the shared core/library (EDS large-data model) — not present on 33CH/33F/33CK. No 512MU806/256GP806 part in XC16 v2.10. */
#elif defined(__dsPIC33CK__) || \
      defined(__dsPIC33CK64MP105__) || defined(__dsPIC33CK64MC105__)
#  include "dspic33ck_regs.h"    /* Microchip dsPIC33CK (single-core dsPIC33C, 16-bit DSC). Same FLAT NVM model as the dual-core 33CH master core (NVMADR/NVMADRU + NVMSRCADR row source) but at different SFR addresses, plus the NEW high-baud UART IP (UxMODE/UxSTAH FIFO) — hence a separate port (src/dspic33ck). MP(general)/MC(motor) share the bootloader path. REAL build: scripts/build_xc_dspic33ck.sh (XC16 v2.10 free). No 64MP106/64MC106 part in XC16 v2.10. */
#elif defined(__dsPIC33AK512MC206__) || defined(__dsPIC33AK512MC506__) || \
      defined(__dsPIC33AK512MPS206__) || defined(__dsPIC33AK512MPS506__) || \
      defined(__dsPIC33AK256MC206__) || defined(__dsPIC33AK256MC506__) || \
      defined(__dsPIC33AK256MPS206__) || defined(__dsPIC33AK256MPS506__) || defined(__dsPIC33AK__)
#  include "dspic33ak_regs.h"    /* Microchip dsPIC33A core (NEW gen, distinct from 33CH): 32-bit SFRs, flat 24-bit flash, new UART block; REAL build with XC-DSC v3.31.01 + <xc.h> */
#elif defined(__PIC24F__) || defined(__PIC24H__) || defined(__PIC24E__) || \
      defined(__PIC24FJ64GA006__) || defined(__PIC24FJ128GA006__) || \
      defined(__PIC24FJ256GA606__) || defined(__PIC24FJ512GA606__) || \
      defined(__PIC24FJ128GA202__) || \
      defined(__PIC24FJ256GB206__) || defined(__PIC24FJ256DA206__) || \
      defined(__PIC24HJ64GP206__) || defined(__PIC24HJ128GP206__) || defined(__PIC24HJ256GP206__) || \
      defined(__PIC24EP256GP206__) || defined(__PIC24EP512GP806__)
#  include "pic24_regs.h"        /* Microchip PIC24F/PIC24H/PIC24E (16-bit, MCU sibling of dsPIC33 — same XC16, 24-bit program word, NVMCON+NVMKEY 0x55/0xAA, UART1; no DSP engine). REAL build via scripts/build_xc_pic24.sh. One header, two SFR maps switched on __PIC24E__: PIC24F & PIC24H share the legacy map (NVMCON@0x760/NVMKEY@0x766, table-latch target, erase 512 / row 64 instr, PORTD@0x2D2); PIC24E uses the dsPIC33E-class map (NVMCON@0x728 + NVMADR/NVMADRU, NVMKEY@0x72E, erase 1024 / row 128 instr, PORTD@0xE30). UART1 @0x220 on all. Siblings differ only in flash/RAM/pins/Fcy — same regs/drivers. (PIC24FJ256GA206 has no gld/DFP in XC16 v2.10 — skipped.) */
#elif defined(__PIC32MX__) || defined(__PIC32MX795F512L__) || defined(__32MX795F512L__) || \
      defined(__32MX110F016B__) || defined(__32MX120F032B__) || defined(__32MX130F064B__) || \
      defined(__32MX150F128B__) || defined(__32MX170F256B__) || defined(__32MX210F016B__) || \
      defined(__32MX220F032B__) || defined(__32MX230F064B__) || defined(__32MX250F128B__) || \
      defined(__32MX270F256B__)
#  include "pic32mx_regs.h"      /* Microchip PIC32MX795F512L (MIPS32 M4K — new ISA: MIPS32), NVMCON flash, UART1; XC32: <xc.h>. Same regs/drivers also serve the small PIC32MX 1xx/2xx parts (110/120/130/150/170 F016B–F256B no-USB + 210/220/230/250/270 USB) — identical M4K core/NVMCON/UART1 IP, only flash/RAM size + pin count differ (each has its own config/targets/pic32mx<part>). XC32 auto-defines __PIC32MX__ for all, so the generic branch already covers them; the explicit __32MX*__ macros document the supported CPNs. */
#elif defined(__PIC32MZ1025W104132__) || defined(__32MZ1025W104132__) || defined(__PIC32MZ_W__)
#  include "pic32mz_w_regs.h"    /* Microchip PIC32MZ1025W104132 (MIPS32 microAptiv/M-class, MZ-W Wi-Fi/WFI32), 1 MB NVMCON flash @0x90000000 (ROW 1 KB / PAGE 4 KB), PPS-remappable UART1; reuses src/pic32mz drivers; XC32: <xc.h>. Must precede the generic __PIC32MZ__ branch (XC32 auto-defines __PIC32MZ__ for the W). */
#elif defined(__PIC32MZ__) || defined(__PIC32MZ2048EFH100__) || defined(__32MZ2048EFH100__) || defined(__PIC32MZ2064DAH169__) || defined(__32MZ2064DAH169__)
#  include "pic32mz_regs.h"      /* Microchip PIC32MZ2048EFH100 (MIPS32 microAptiv/M-class) + MZ-DA sibling PIC32MZ2064DAH169 (graphics; same map), 2 MB NVMCON flash @0x9D000000 (ROW 2 KB / PAGE 16 KB), PPS-remappable UART1; XC32: <xc.h> */
#elif defined(__PIC32MK__) || defined(__PIC32MK1024MCF064__) || defined(__32MK1024MCF064__) || defined(__PIC32MK1024GPK064__) || defined(__32MK1024GPK064__)
#  include "pic32mk_regs.h"      /* Microchip PIC32MK1024MCF064 (motor-control) + MK-GP sibling PIC32MK1024GPK064 (general-purpose; same map), MIPS32 microAptiv/M-class, 1 MB NVMCON flash @0x9D000000 (ROW 512 B / PAGE 4 KB), PPS-remappable UART1; XC32: <xc.h> */
#elif defined(__PIC32MM__)
#  include "pic32mm_regs.h"      /* Microchip PIC32MM (GPM/GPL, MIPS32 microAptiv UC, microMIPS-only ISA), ≤256 KB NVMCON flash @0x9D000000 (ROW 256 B / PAGE 2 KB), PPS-remappable UART1; reuses the MX/MZ NVMCON+NVMKEY flow via src/pic32mm; XC32 auto-defines __PIC32MM__ for all GPM/GPL parts, <xc.h> */
#elif defined(__PIC32CM1216MC00048__) || defined(__PIC32CM_MC__)
#  include "pic32cm_mc_regs.h"   /* Microchip PIC32CM1216MC00048 (Cortex-M0+, ARMv6-M, motor-control); hand-written FLAT header (no DFP), SAMC21-gen SERCOM + U2207-style row-erase NVMCTRL; shared src/pic32cm flat drivers */
#elif defined(__PIC32CM6408PL10032__) || defined(__PIC32CM_PL__)
#  include "pic32cm_mc_regs.h"   /* Microchip PIC32CM6408PL10032 (Cortex-M0+, ARMv6-M, PL10 general-purpose); same SAMC21-gen IP as the MC sibling — reuses pic32cm_mc_regs.h + shared src/pic32cm flat drivers (64 KB flash / 8 KB SRAM) */
#elif defined(__PIC32CM2532JH00048__) || defined(__PIC32CM_JH__)
#  include "pic32cm_mc_regs.h"   /* Microchip PIC32CM2532JH00048 (Cortex-M0+, ARMv6-M, JH general-purpose, 48-pin); same SAMC21-gen IP as the MC/PL siblings — reuses pic32cm_mc_regs.h + shared src/pic32cm flat drivers (256 KB flash / 32 KB SRAM — largest-flash PIC32CM port) */
#elif defined(__PIC32CM5164LS00048__) || defined(__PIC32CM_LS__)
#  include "pic32cm_ls_regs.h"   /* Microchip PIC32CM5164LS00048 (Cortex-M23, ARMv8-M baseline, TrustZone); hand-written FLAT header (no DFP), SAML-gen SERCOM + U2802-style row-erase NVMCTRL; shared src/pic32cm flat drivers */
#elif defined(__PIC32CM1216LS00048__)
#  include "pic32cm_ls_regs.h"   /* Microchip PIC32CM1216LS00048 (Cortex-M23, ARMv8-M baseline, TrustZone LS); same SAML-gen IP as the 5164LS sibling — reuses pic32cm_ls_regs.h + shared src/pic32cm flat drivers (128 KB flash / 16 KB SRAM, 48-pin) */
#elif defined(__PIC32CM1216LE00048__) || defined(__PIC32CM_LE__)
#  include "pic32cm_ls_regs.h"   /* Microchip PIC32CM1216LE00048 (Cortex-M23, ARMv8-M baseline, TrustZone); same SAML-gen IP as the LS sibling — reuses pic32cm_ls_regs.h + shared src/pic32cm flat drivers (128 KB flash / 16 KB SRAM, 48-pin) */
#elif defined(__PIC32CM5164LE00048__)
#  include "pic32cm_ls_regs.h"   /* Microchip PIC32CM5164LE00048 (Cortex-M23, ARMv8-M baseline, TrustZone LE); same SAML-gen IP as the 1216LE/5164LS siblings — reuses pic32cm_ls_regs.h + shared src/pic32cm flat drivers (512 KB flash / 64 KB SRAM, 48-pin — largest M23 flash) */
#elif defined(__PIC32CK2051SG01100__) || defined(__PIC32CK__)
#  include "pic32ck_regs.h"      /* Microchip PIC32CK2051SG01100 (Cortex-M33, ARMv8-M mainline, TrustZone); hand-written FLAT header (no DFP), SAME51-gen SERCOM + U2409-style block-erase NVMCTRL */
#elif defined(__PIC32CZ8110CA80208__) || defined(__PIC32CZ__)
#  include "pic32cz_regs.h"      /* Microchip PIC32CZ8110CA80208 (Cortex-M33, ARMv8-M mainline, TrustZone); hand-written FLAT header (no DFP), SAME51-gen SERCOM + U2409-style block-erase NVMCTRL; 8 MB flash sibling of PIC32CK */
#elif defined(__PIC32CX1025SG61100__) || defined(__PIC32CX1025SG61128__) || defined(__PIC32CX_SG__)
#  include "pic32cx_sg_regs.h"   /* Microchip PIC32CX-SG61 (PIC32CX1025SG61100 100-pin / SG61128 128-pin; Cortex-M4F, ARMv7E-M); hand-written FLAT header with REAL bases/memory-map from the installed PIC32CX-SG61_DFP, SAME54-gen SERCOM + U2409-style block-erase NVMCTRL; 1 MB flash / 256 KB SRAM; M4F sibling of the PIC32CK/PIC32CZ M33 ports */
#else
#  error "mcu.h: no part defined (e.g. -D__SAMD20J18__, -D__SAMD21G18A__, or -mmcu=...)"
#endif

#endif /* MCU_H */

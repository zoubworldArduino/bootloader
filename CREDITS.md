# Credits & third-party notices

Our own code is released under the project `LICENSE` (Apache-2.0). Per directive #29/Q7,
we **respect every third-party license**, keep original **author names** and the
**location of the original source**, and never import incompatible code into our tree.

## Vendored third-party code

| Path | Origin | Author / Owner | License | Source location |
|---|---|---|---|---|
| `src/samd20/cmsis/` | ATSAMD20J18 Device Family Pack headers | Microchip Technology Inc. | Microchip header license (use with Microchip products) | Microchip `ATSAMD20_DFP`; mirrored under `extern/mchp-bootloader-uart/.../packs/ATSAMD20J18_DFP` |
| `cmsis/core/` | ARM CMSIS Core (Cortex-M0+) | ARM Limited | Apache-2.0 | ARM CMSIS 4.5.0 (`.../tools/CMSIS/4.5.0/CMSIS/Include`) |
| `src/same51/cmsis/`, `src/saml21/cmsis/` | SAME51 / SAML21 CMSIS device headers | Microchip Technology Inc. (Atmel) | Apache-2.0 | `cmsis-header-sam` (same51, saml21b) |
| `src/same54/cmsis/` | SAME54P20A CMSIS device headers | Atmel Corporation / Microchip Technology Inc. | Apache-2.0 | `cmsis-header-sam` (same54); mirrored under `extern/uf2-samdx1/lib/same54/include` |
| `src/same53/cmsis/` | SAME53 J-package CMSIS device headers (re-include the register-identical SAME51 headers; SAME53 is the exact SAME51 sibling for every block the BL uses) | Atmel Corporation / Microchip Technology Inc. | Apache-2.0 | thin headers over `src/same51/cmsis` (`cmsis-header-sam` same51); SAME53 register identity verified against `cmsis-header-sam` same53 |
| `src/saml22/cmsis/` | SAML22 J-package CMSIS device headers (base-address map + GCLK IDs; reuse the register-identical **SAML21** union register-field headers) | Atmel Corporation / Microchip Technology Inc. | Apache-2.0 | union register-field headers from `src/saml21/cmsis` (`cmsis-header-sam` saml21b); SAML22 base map + field identity cross-checked against the Microchip `SAML22_DFP` (MPLAB X) |
| `src/kinetis/cmsis/MK64F12.h`, `system_MK64F12.h` | Kinetis MK64F12 CMSIS device header | Freescale Semiconductor, Inc. (NXP) | BSD-3-Clause | `extern/nxp-kinetis-mcuboot/.../devices/MK64F12` |
| `src/avr_du/regs/ioavr32du32.h` | AVR32DU32 device I/O header | Microchip Technology Inc. | avr-libc (modified-BSD) | local `avr-libc` AVR-Dx iosym header |
| `src/kinetis/cmsis/MK66F18.h`, `system_MK66F18.h` | Kinetis MK66F18 CMSIS device header | Freescale Semiconductor, Inc. (NXP) | BSD-3-Clause | `extern/nxp-kinetis-mcuboot/.../devices/MK66F18` |

## Hand-written device headers (NOT vendored — clean-room from public manuals)

These minimal register headers were typed by hand from the published vendor
Technical Reference Manuals (register names/addresses are facts, not copyrightable
code). They are our own files under Apache-2.0; no vendor SDK header was copied:

| Path | Reference manual |
|---|---|
| `src/gd32vf103/gd32vf103.h` | GigaDevice GD32VF103 User Manual |
| `src/esp32c3/soc/esp32c3_regs.h` | Espressif ESP32-C3 Technical Reference Manual |
| `src/samv71/cmsis/samv71q21b.h` | Microchip SAM V71 Series Data Sheet (EEFC/UART/PIO/PMC register maps); Cortex-M7 core via ARM `core_cm7.h` from `cmsis/core5` |
| `src/pic18/regs/pic18f46k50_regs.h` | Microchip PIC18F46K50 Data Sheet (DS30000684); under `-D__XC8` defers to vendor `<xc.h>` |
| `src/dspic/regs/dspic33ch_regs.h` | Microchip dsPIC33CH512MP508 family reference manual |
| `src/dspic33ak/regs/dspic33ak_regs.h` | Microchip dsPIC33AK family (dsPIC33A core) data sheet + family reference manual (NVMCON/NVMADR/NVMDATA0..3/NVMSRCADR flash, new-block UART UxCON/UxSTAT/UxBRG/UxRXB/UxTXB, I/O Ports). SFRs come from the vendor `<xc.h>` under `-DBL_XC_DSC` (XC-DSC v3.31.01 + dsPIC33AK-MC_DFP 1.4.172, `p33AK512MC206.h`); the header adds only flash geometry kept outside the `#if`. NEW gen distinct from dsPIC33CH/33C; pin-compatible group TQFP/QFN-64-4 (8 devices) |
| `src/pic32mx/regs/pic32mx_regs.h` | Microchip PIC32MX795F512L Data Sheet (DS60001156) + PIC32 Family Reference Manual (Flash Programming / NVMCON-NVMKEY, UART, I/O Ports, Reset). SFRs come from the vendor `<xc.h>` (XC32 + PIC32MX_DFP 1.6.369, `p32mx795f512l.h`); the header adds only flash geometry + KSEG0/1 KVA↔PA helpers — NEW ISA: MIPS32 (M4K core) |
| `src/esp32s3/soc/esp32s3_regs.h` | Espressif ESP32-S3 Technical Reference Manual |
| `src/esp32s3/soc/esp32s3_rom.h` | Espressif ESP32-S3 ROM API (public SPIFlash/Cache surface) |
| `src/nrf52840/regs/nrf52840_regs.h` | Nordic Semiconductor nRF52840 Product Specification (NVMC/UART0/GPIO P0 register maps); Cortex-M4F core via ARM `core_cm4.h` from `cmsis/core5` |
| `src/ch32v307/regs/ch32v307_regs.h` | WCH CH32V307 Reference Manual / Datasheet (RCC/GPIO/USART1/FLASH; STM32F1-clone IP with WCH register names) |
| `src/stm32f1/regs/stm32f103_regs.h` | STMicroelectronics RM0008 Reference Manual + STM32F103x8/B Datasheet (RCC/GPIOA/USART1/FLASH FPEC register maps; F1 1 KB page + half-word program); Cortex-M3 core via ARM `core_cm3.h` from `cmsis/core` |
| `src/stm32g4/regs/stm32g431_regs.h` | STMicroelectronics RM0440 Reference Manual + STM32G431 Datasheet (RCC AHB2/APB1ENR1, GPIOA, USART2 ISR/RDR/TDR, FLASH FPEC G4 register maps; 2 KB page erase via CR.PNB + double-word/64-bit program); Cortex-M4F core via ARM `core_cm4.h` from `cmsis/core5` — 3rd ST family (G4) |
| `src/efm32gg/regs/efm32gg_regs.h` | Silicon Labs / Energy Micro EFM32GG (Giant Gecko) Reference Manual (CMU/MSC/USART-UART0/GPIO register maps); Cortex-M3 core via ARM `core_cm3.h` from `cmsis/core` — new ARM vendor (Silicon Labs) |
| `src/tm4c123/regs/tm4c123_regs.h` | Texas Instruments TM4C123GH6PM Datasheet (SPMS376): SYSCTL run-mode clock gating, TI FLASHCTL FMA/FMD/FMC (WRKEY=0xA442, 1 KB page erase / 32-bit word program), PL011-like UART0, GPIO PORTA/PORTF register maps; Cortex-M4F core via ARM `core_cm4.h` from `cmsis/core5` — new ARM vendor (Texas Instruments / Tiva C) |
| `src/ra4m1/regs/ra4m1_regs.h` | Renesas RA4M1 Group User's Manual (R01UH0887): SYSTEM PRCR/MSTPCRB module-stop gating, FACI/FCU code-flash command interface (FENTRYR P/E mode, FSADDR/FEADDR/FSTATR, 0x20/0xD0 block erase / 0xE8/0xD0 program — FACI byte stream is a hand-written plausible reconstruction, TODO HW), SCI2 async UART (SMR/BRR/SCR/SSR/TDR/RDR), PFS port-function-select + PORT1 register maps; Cortex-M4F core via ARM `core_cm4.h` from `cmsis/core5` — new ARM vendor (Renesas / RA, Arduino UNO R4 MCU) |

## Reference implementations studied (NOT copied)

We studied the mechanics of these to design our own clean-room code (see `extern/`):
Optiboot (GPL), Arduino cores (LGPL), Adafruit uf2-samdx1, MCUboot (Apache-2.0),
Microchip MPLAB Harmony bootloaders, ST Open Bootloader, NXP Kinetis MCUBOOT, OpenBLT.
Algorithms/conventions reused are reimplemented; this file records the lineage.

The RP2040 port (`src/rp2040/`) uses a **hand-written** minimal register header
(`src/rp2040/regs/rp2040_regs.h`, our copyright) because the Raspberry Pi Pico SDK was
not present on the build machine; addresses come from the public RP2040 datasheet. The
bootrom flash-function interface and the boot2 + CRC32 image layout are RP2040 hardware
contracts (datasheet 2.8.3 / 2.8.1.3.1); the BSD-3-Clause Pico SDK was studied for the
ROM-lookup mechanics but no SDK code was copied.

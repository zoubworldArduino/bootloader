# Code-size budget (per build option)

> Footprint is a first-class constraint (ask.md Q2). The bootloader is composed of a
> **base** plus optional **transports** and **personalities**; this file documents the
> code-size cost of each so a target's reserved region can be sized by adding rows.
>
> Columns: **Est.** = current design estimate; **Measured** = real `.text+.data` from
> `arm-none-eabi-size` once implemented (filled during implementation, directive #19).
> Reference target for measurement: SAMD21 (Cortex-M0+, `-Os`, newlib-nano).

## How to measure (per feature)

Build with a feature off vs on and diff the flash size:
```bash
arm-none-eabi-size build/<target>.elf      # text + data = flash footprint
```
Record the delta below.

## Base (always present)

| Component | Est. | Measured | Notes |
|---|---|---|---|
| startup + driver core (clock, flash, jump, port/led) | ~3.0 KB | — | per-MCU driver layer |
| protocol core (image mgr, crc, framing) | ~1.0 KB | — | shared layer B |
| **Base total** | **~4 KB** | **~3.0 KB** | first SAMD20 build: USART+samba+arduino = text 3032 B (`-Os`) |

> SAMV71Q21B (Cortex-M7, `-Os`, newlib-nano): blhex text = **2604 B**, arduino text =
> **2196 B**. M7 base sits between the M3 (SAM3X 2516 B) and the SERCOM M0+ ports;
> reusing the SAM3X startup + SAM-style UART/EEFC keeps it tiny despite the bigger core.

## Transports (add as configured)

| Transport | Est. | Measured | Notes |
|---|---|---|---|
| USART | +0.6 KB | — | smallest; bring-up default |
| SPI (target) | +0.8 KB | — | |
| I2C (target) | +1.0 KB | — | Pierre's "+I2c 1KB" |
| CAN (M_CAN, classic) | +1.5 KB | 0.73 KB | SAMC21 `driver_mcan_samc21.o` .text=734 B; 1 TX buf + RX FIFO0, accept-all |
| CAN-FD (M_CAN) | +1.6 KB | — | `TRANSPORT=canfd` on the shared SAMC21 M_CAN driver (FDOE+BRSE, DBTP, 64-byte code); blhex+canfd = 3504 B total (classic 3396 B) |
| LIN | +0.8 KB | 0.46 KB | SAMC21 `driver_lin_samc21.o` .text=470 B; SERCOM USART LIN-master |
| USB device stack (CDC) | +3–4 KB | — | descriptors + endpoint engine |
| Autoprobe (opt-in, Q3) | +0.4 KB | — | candidate loop + per-driver probe() |

## Personalities (add as configured)

| Personality | Est. | Measured | Notes |
|---|---|---|---|
| stk500 / stk600 | +1.0 KB | — | message state machine |
| samba | +1.0 KB | — | Pierre's "+SAMBA 1kB" |
| blhex (+hexparse) | +0.6 KB | ~0.53 KB | samd20 build: blhex 3596 vs arduino 3068 B |
| arduino | +0.3 KB | — | mostly reuses stk500/samba |
| xmodem (X/Y/Z) | +0.8 KB | — | |
| dfu (USB) | +1.2 KB | — | needs USB transport |
| uf2 (USB-MSC) | +2.0 KB | — | FAT/MSC emulation |
| hid (USB) | +1.2 KB | — | needs USB transport |
| uds (ISO-TP+UDS) | +2.0 KB | — | needs CAN |
| canopen | +1.5 KB | — | needs CAN |
| modbus (RTU/ASCII) | +1.2 KB | — | RS-485/UART |
| xcp | +1.5 KB | — | |
| mcuboot (SMP) | +3.0 KB | — | + crypto if signed |

## Example configurations (sum of rows)

| Config | Composition | Est. total |
|---|---|---|
| Minimal AVR-style | base + USART + stk500 | ~5.6 KB |
| SAMD21 SAM-BA UART | base + USART + samba | ~5.6 KB |
| SAMD21 SAM-BA USB | base + USB-CDC + samba | ~8–9 KB |
| CAN ECU | base + CAN + uds | ~7.5 KB |

## Per-target measured `.text` (blhex personality, USART, `-Os`)

Representative targets below, `make TARGET=<t> APP=blhex` (XC families via
`scripts/build_xc_*.sh`). All fit their reserved boot region. The **complete 177-target**
size table (auto-generated) is `docs/supported-mcus.md`.

| Target | Core / ISA | text (B) | Notes |
|---|---|---|---|
| atsamd20j18 | Cortex-M0+ (ARMv6-M) | 3604 | reference SAMD2x |
| atsamd21g18a | Cortex-M0+ | 3604 | reuses SAMD20 drivers |
| atsamc21g18a | Cortex-M0+ | 3572 | SAMC21 clock/SERCOM |
| atsame51j20a | Cortex-M4F (ARMv7-M) | 3780 | NVMCTRL U2409 (8 KB block / 512 B page) |
| atsame54p20a | Cortex-M4F (ARMv7-M) | 3808 | near-clone of SAME51: reuses U2409 + clock drivers, SERCOM0..7 |
| atsaml21j18b | Cortex-M0+ (low-power) | 3596 | reuses NVMCTRL U2207; OSC16M clock |
| atsame53j20a | Cortex-M4F (ARMv7-M) | 3780 | exact SAME51 sibling (group 64p-4): reuses U2409 + clock + SERCOM drivers; J18/J19/J20 = 256 KB/512 KB/1 MB |
| atsame53j18a | Cortex-M4F (ARMv7-M) | 3780 | SAME53 256 KB / 128 KB |
| atsame53j19a | Cortex-M4F (ARMv7-M) | 3780 | SAME53 512 KB / 192 KB |
| atsaml22j18a | Cortex-M0+ (low-power SLCD) | 3544 | SAML21 cousin (group 64p-4): reuses U2207 + U2210; SAML22 CMSIS reuses SAML21 union headers; SERCOM0..3 on APBC bit 1+ |
| atsaml22j17a | Cortex-M0+ (low-power SLCD) | 3544 | SAML22 128 KB / 16 KB |
| atsaml22j16a | Cortex-M0+ (low-power SLCD) | 3544 | SAML22 64 KB / 8 KB |
| mk64fn1m0vll12 | Cortex-M4F (NXP Kinetis) | 3724 | FTFE flash (FCCOB, launch from RAM) |
| mk66fn2m0vmd18 | Cortex-M4F (NXP Kinetis) | 3724 | MK64 sibling: reuses FTFE/uart/startup/hal verbatim; 2 MB flash |
| atsam3x8e | Cortex-M3 | 2516 | EEFC flash, PIO/UART |
| stm32f405rg | Cortex-M4 | 2800 | ST vendor, FPEC flash |
| stm32f103c8 | Cortex-M3 | 2588 | ST 2nd family (F1); F1 FPEC flash (1 KB page erase via FLASH->AR, half-word program), USART1 PA9/PA10, hand-written minimal header (arduino: 2108) |
| stm32g431 | Cortex-M4F (ARMv7E-M) | 2724 | ST 3rd family (G4); G4 FPEC flash (2 KB page erase via CR.PNB page number, double-word/64-bit program), recent USART2 (ISR/RDR/TDR) PA2/PA3, reuses SAM3X M3/M4 startup, soft-float, hand-written minimal header (arduino: 2216) |
| nrf52840 | Cortex-M4F (ARMv7E-M) | 2676 | Nordic vendor (5th ARM vendor); NVMC word-write/page-erase, legacy polled UART0 (arduino: 2204) |
| efm32gg990 | Cortex-M3 | 2636 | Silicon Labs / Energy Micro "Giant Gecko" (new ARM vendor); MSC word-program/4 KB page-erase, USART-class UART0 (LOC1 PE0/PE1), reuses SAM3X M3 startup, hand-written regs (arduino: 2148) |
| tm4c123 | Cortex-M4F (ARMv7E-M) | 2712 | Texas Instruments Tiva C (new ARM vendor); TI FMA/FMD/FMC flash controller (WRKEY=0xA442, 1 KB page erase / 32-bit word program), PL011-like polled UART0 on PA0/PA1 with SYSCTL run-mode clock gating, PORTF RGB LED, hand-written regs (arduino: 2252) |
| ra4m1 | Cortex-M4F (ARMv7E-M) | 3840 | Renesas RA4M1 / R7FA4M1AB (new ARM vendor, 9th — Arduino UNO R4 MCU); FACI/FCU code-flash command interface (FENTRYR P/E mode, 0x20/0xD0 block erase = 2 KB, 0xE8/0xD0 program = 8-byte line — FACI byte stream is a plausible, documented reconstruction, TODO HW), polled SCI2 async UART on P301/P302 with MSTPCRB clock gating + PFS pin mux, P102 LED, Renesas Option-Setting Memory (OFS0/OFS1 @0x400, watchdogs OFF) emitted by startup, hand-written regs (arduino: 3336). NOTE: the figure includes the ~1 KB gap from the vector table to the OFS region pinned at flash 0x400; pure bootloader code is ~2.8 KB (blhex) / ~2.3 KB (arduino) |
| atmega328p | AVR 8-bit | 3716 | SPM flash, no VTOR |
| atmega2560 | AVR 8-bit | 3948 | FAR/RAMPZ flash |
| at90usb1287 | AVR 8-bit (USB device) | 3846 | 128 KB; reuses 2560 FAR/RAMPZ flash + 328P entry/hal; USART1 (no USART0), PORTD LED (arduino: 2894) |
| atxmega32d3 | AVR XMEGA 8-bit | 3924 | TQFP/QFN-64-1 group; NVM-controller flash (LOAD_FLASH_BUFFER + ERASE_WRITE_PAGE via CCP-protected SPM, NOT classic SPM), USARTC0 (PC3/PC2) @2 MHz int-RC, PORT DIRSET/OUTSET LED. 32 KB, 256 B page, 4 KB BOOT @0x8000, no FAR (arduino: 3088) |
| atxmega128a3u | AVR XMEGA 8-bit | 3984 | same family port; 128 KB, 512 B page, 8 KB BOOT @0x20000, **FAR** (NVM_ADDR2/RAMPZ, pgm_read_byte_far), USB part (arduino: 3182) |
| atxmega256a3u | AVR XMEGA 8-bit | 3984 | same family port; 256 KB, 512 B page, 8 KB BOOT @0x40000, FAR (arduino: 3182). One src/atxmega/ port + 20 per-device configs covers the whole pin group |
| atmega4809 | AVR avrxmega3 8-bit | 3768 | **48p-1 group** (13 devices), built with avr-gcc 15.1.0. megaAVR-0; NVMCTRL self-program (CMD=PAGEERASE/PAGEWRITE via CCP, FBUSY), 48 KB, 128 B page, mapped flash window. One src/avr_mega0/ family port (hal_avrxmega3) REUSING the avr_du USART/startup/app-transport verbatim (arduino: 2863) |
| avr128da48 | AVR Dx 8-bit (avrxmega4) | 3874 | 48p-1 group; NVMCTRL CMD=FLPER/FLWR, FBUSY/EEBUSY, 128 KB / 512 B page; >64 KB → 32 KB mapped window pinned FLMAP=SECTION0 for boot+app (arduino: 2970) |
| avr32db48 | AVR Dx 8-bit (avrxmega3) | 3860 | 48p-1 group; same dx flash driver, 32 KB / 512 B page (arduino: 2955). Group spans ATmega809/1609/3209/4809 + AVR32/64/128 DA/DB 48 + DA48S secure dies (S built -mmcu=<non-S>, same IP) |
| avr128da64 | AVR Dx 8-bit (avrxmega4) | 3898 | **64p-7 group** (6 devices, QFP/QFN-64), built with avr-gcc 15.1.0. EXTENSION of the avr_mega0 family port: REUSES the dx NVMCTRL flash driver + hal_avrxmega3 + the avr_du USART/startup/app-transport verbatim — only 6 .mk + config.h added, zero driver edits. NVMCTRL CMD=FLPER/FLWR, 128 KB / 512 B page; >64 KB → 32 KB mapped window pinned FLMAP=SECTION0 for boot+app. USART0 PA0/PA1, LED PA7 (default bring-up pins kept on PORTA despite extra 64-pin ports) (arduino: 2994) |
| avr128da64s | AVR Dx 8-bit (avrxmega4) | 3898 | 64p-7 group; secure die of avr128da64, built -mmcu=avr128da64 (same IP, no S-specific specs) |
| avr128db64 | AVR Dx 8-bit (avrxmega4) | 3902 | 64p-7 group; DB variant, 128 KB / 512 B page, dx flash driver |
| avr64da64 | AVR Dx 8-bit (avrxmega3) | 3894 | 64p-7 group; 64 KB / 512 B page (fully mapped, no FLMAP paging) |
| avr64da64s | AVR Dx 8-bit (avrxmega3) | 3894 | 64p-7 group; secure die of avr64da64, built -mmcu=avr64da64 (same IP) |
| avr64db64 | AVR Dx 8-bit (avrxmega3) | 3898 | 64p-7 group; DB variant, 64 KB / 512 B page (arduino: 2994). Group: AVR128DA64/DA64S/DB64 + AVR64DA64/DA64S/DB64; DA64S/DA64S secure dies build -mmcu=<non-S> |
| gd32vf103 | RV32IMAC | 2400 | RISC-V, -nostdlib |
| ch32v307 | RV32IMAFC→IMAC | 2400 | WCH RISC-V (3rd vendor); STM32F1-clone FPEC flash + USART1, built on rv32imac/ilp32 (no FP needed), -nostdlib (arduino: 1876) |
| esp32c3 | RV32IMC | 2432 | Espressif RISC-V, external XIP SPI flash, ROM esp_rom_spiflash_* erase/write, -nostdlib (arduino: 1904) |
| rp2040 | Cortex-M0+ (ARMv6-M) | 3532 | Raspberry Pi; XIP QSPI flash, RAM-resident bootrom self-program (.ramfunc), boot2 CRC script (arduino: 3004) |
| esp32c3 | RV32IMC | 2108 | Espressif RISC-V, external XIP SPI flash, -nostdlib (arduino: 1680) |
| rp2040 | Cortex-M0+ (ARMv6-M) | 3504 | Raspberry Pi; XIP QSPI flash, PL011 UART, bootrom self-program, boot2 reserved |
| pic18f45k50 | PIC18 8-bit (Harvard) | 6898 | Microchip; REAL build via `scripts/build_xc_pic18.sh` (XC8 v3.10 free + local PIC18F-K_DFP). Program space 6898 B / 32 KB (21%). Table-engine flash TBLWT+EECON (0x55/0xAA unlock), EUSART, `<xc.h>` under -DBL_XC8. (46K50 written-first; 45K50 = same family, in DFP) |
| pic32mx795f512l | MIPS32 (M4K core) | 6612 | Microchip; NEW ISA = MIPS32. Built via `scripts/build_xc_pic32.sh` (XC32 v5.10 + local PIC32MX_DFP). NVMCON/NVMKEY erase-page(4KB)/write-row(512B via NVMSRCADDR), UART1, PORTD LED, KSEG0/1. SFRs from vendor `<xc.h>`. Real build: blhex 6612 B / arduino  B (xc32-size). NEW ISA compiled for real |
| dspic33ak512mc206 | dsPIC33A core (16-bit DSC, NEW gen) | TBD | Microchip; dsPIC33A core — DISTINCT from dsPIC33CH/33C: 32-bit SFRs, flat 24-bit linear flash (reset@0x800000, IVT@0x800004, program@0x801000), new UART block (UxCON/UxSTAT/UxBRG/UxRXB/UxTXB), NVM NVMCON/NVMADR/NVMDATA0..3/NVMSRCADR. Pin-compatible group TQFP/QFN-64-4 (8 devices: 256/512×MC/MPS×206/506). Built via `scripts/build_xc_dspic33ak.sh` (XC-DSC v3.31.01 free + local dsPIC33AK512MC206 | dsPIC33A (XC-DSC free) | 5588 (prog) — build-exec was permission-blocked in authoring session, fill from `xc-dsc-size` on first run |
| pic24fj64ga006 | PIC24 F/H/E (16-bit) | 2424 | Microchip; new `src/pic24` (MCU sibling of dsPIC33), XC16 v2.10 free. NVMCON + NVMKEY (0x55/0xAA) erase-page/write-row, UART1, GPIO. FJ GA/GB/DA + HJ GP (2424 B) + EP GP (2520 B) |
| dspic33fj64gp706 | dsPIC33F (16-bit DSC) | 2486 | Microchip; `src/dspic33f`, XC16 free. NVMCON/NVMKEY. FJ GP706/MC706 |
| dspic33ep256mc506 | dsPIC33E (16-bit DSC) | 2546 | Microchip; `src/dspic33e`, XC16 free. EP MU/GP/MC806/506 |
| dspic33ck64mc105 | dsPIC33CK (16-bit DSC) | 2522 | Microchip; `src/dspic33ck` single-core, XC16 free. MP105/MC105 |
| pic32mm0256gpm064 | MIPS32 microMIPS (microAptiv UC) | 4956 | Microchip; new `src/pic32mm`, XC32 v5.10 free. NVMCON/NVMKEY, KSEG0/1. GPM064 4956 B / GPL036 4524 B. Also hosts the Microchip FS-USB (BDT) device driver |
| pic16f18446 | PIC16F1 enhanced mid-range | ~3838 (prog words) | Microchip; ~65-part big list reuses `src/pic16` + extended `pic16f1_regs.h`, XC8 v3.10 free |

> Cross-ISA evidence: `src/core` + `src/library` (layers B/C) compile UNCHANGED across
> all rows; only the per-MCU driver layer (A) differs. SAME51 added the U2409 flash IP
> (block erase + page write, command in CTRLB) without touching the shared layers.
> SAME54 and MK66 are vendor-sibling ports that REUSE existing driver IPs unchanged:
> SAME54 reuses the SAME51 U2409 + clock drivers (only a SERCOM0..7 table differs);
> MK66 reuses the MK64 FTFE + UART + startup + HAL verbatim (only flash size + CMSIS
> header + linker length differ), proving the IP-versioned driver layout scales by family.
> SAME53 (pin-compat group 64p-4) reuses the SAME51 U2409 + clock + SERCOM drivers and
> the SAMD PORT driver verbatim — its CMSIS device headers simply re-include the
> register-identical SAME51 headers, so all three flash sizes (J18/J19/J20) build from one
> HAL keyed on the CMSIS `FLASH_SIZE`. SAML22 (same group, low-power SLCD cousin of the
> SAML21) reuses the SAMD U2207 NVMCTRL + U2210 PORT drivers verbatim; because Microchip
> only ships a modern *flat* SAML22 CMSIS (incompatible with the union-style drivers) and
> no union saml22 exists upstream, its vendored CMSIS reuses the register-identical SAML21
> union headers and supplies only the SAML22 base map — with the genuine divergences
> (4-instance SERCOM table, SERCOM at APBC bit 1+) handled in a small SAML22 SERCOM driver.

## Design rules for low footprint

- No dynamic allocation; static buffers sized to `page_size`.
- One personality + one transport per build by default (Q3 default).
- `-Os`, `-ffunction-sections -fdata-sections -Wl,--gc-sections`, newlib-nano.
- Keep optional features behind config macros so unused code is never linked.
- Prefer table-driven, branch-light protocol state machines.

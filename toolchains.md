# Toolchains matrix (directive #48)

The project spans **6 ISAs**, so it needs several cross toolchains. This file lists what
each target group needs, the install command, and the current status on this machine.

> I cannot auto-install: `sudo` is not passwordless here and disk is ~93% full. Run
> `scripts/setup_toolchains.sh` yourself (e.g. `! sudo bash scripts/setup_toolchains.sh`),
> or install the proprietary ones manually from the vendor links below.

| ISA | Targets | Toolchain | Install | Status |
|---|---|---|---|---|
| ARM Cortex-M | SAMx, PIC32C/CM/CX/CK, STM32, MK64F, RP2040 | `arm-none-eabi-gcc` | `apt install gcc-arm-none-eabi` | ✅ installed (13.2.1) |
| AVR 8-bit | ATmega, AT90CAN/USB | `avr-gcc` + `avr-libc` | `apt install gcc-avr avr-libc avrdude` | ✅ installed (7.3.0) |
| AVR Dx/Ex (incl. **AVR32DU32** USB) | AVR DA/DB/DD/DU/EA/EB | `avr-gcc` ≥12 + AVR-Dx_DFP atpack | newer `avr-gcc` (7.3.0 lacks the `-mmcu`); DFP io header is local | ⚠ header local, gcc 7.3.0 too old |
| AVR32 | AT32UC3 A1/A4/B/C/L | `avr32-gcc` (Atmel, legacy) | Atmel AVR32 GNU Toolchain (legacy download) | ❌ manual |
| MIPS32 | PIC32MX/MZ EF/MK MC/MT | XC32 (Microchip) or `mips-mti-elf-gcc` | Microchip MPLAB XC32 installer | ❌ manual |
| Xtensa LX7 | ESP32-S3 | `xtensa-esp32s3-elf-gcc` (ESP-IDF) | `git clone esp-idf && ./install.sh esp32s3` | ❌ manual |
| PIC 8-bit | **PIC18FxxK50** (USB), PIC16F13/17/18/152/184xx | XC8 (Microchip) | Microchip MPLAB XC8 installer | ❌ manual |
| dsPIC 16-bit | **dsPIC33CH/32CH** (USB), dsPIC33 | XC16 / XC-DSC (Microchip) | Microchip MPLAB XC16 installer | ❌ manual |
| RISC-V RV32 | **GD32VF103, ESP32-C3** | `riscv64-unknown-elf-gcc` | `apt install gcc-riscv64-unknown-elf` | ✅ installed & in use |
| Host (unit tests + PC tools) | x86-64 Linux | `gcc` / `make` | already present | ✅ |

## Vendor links (proprietary / manual)
- **MPLAB XC8 / XC32**: https://www.microchip.com/mplab/compilers (free "PRO eval" / free tier)
- **AVR32 toolchain**: legacy Atmel AVR Toolchain (AVR32 GNU), archived on Microchip.
- **ESP-IDF (Xtensa)**: https://github.com/espressif/esp-idf → `install.sh`.

## Notes
- The **bootloader build is gcc + Make** (#6). PIC16/PIC18 (XC8) and PIC32-MIPS (XC32) use
  Microchip compilers → they get a **separate build path** (not the arm/avr Makefile flow).
- Disk is tight (~7 GB free). ESP-IDF + XC32 + XC8 are large; install selectively.

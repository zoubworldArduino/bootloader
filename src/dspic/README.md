# dsPIC33CH (Microchip 16-bit DSC) port

A 6th instruction-set family in this tree: **dsPIC** (Microchip's 16-bit Digital Signal
Controller — Harvard, 24-bit instructions in a word-addressed program flash). Not ARM,
not AVR, not RISC-V, not AVR32. Same 3-layer architecture: the arch-agnostic core/library
are reused unchanged; only this driver layer is dsPIC-specific.

## Nomenclature: requested "dsPIC32CH" → actually dsPIC33CH

The chip was requested as **"dsPIC32CH"**, which does **not exist** in Microchip's
catalogue (the "32" line is PIC32, a MIPS/RISC-V MCU, not a dsPIC DSC). The closest real
part is the **dsPIC33CH** family — 16-bit DSC, dual-core (master + slave), some variants
USB-capable. This port targets the **dsPIC33CH512MP508** on its **master core**.

## ⚠️ Status: written, NOT compiled/verified here

- The Microchip **XC16** compiler is **not installed** (`which xc16-gcc` → nothing), and
  the Microchip device headers (`<xc.h>` for the selected `-mcpu`) are absent. So this
  port is **excluded from the GCC build sweep** and the register definitions in
  `regs/dspic33ch_regs.h` are a **minimal, UNVERIFIED** transcription from the
  dsPIC33CH512MP508 family reference manual.
- To build & verify: install **MPLAB XC16**, then either keep the hand header or replace
  it with `#include <xc.h>` (guarded by `#ifdef __XC16`), and build with
  `xc16-gcc -mcpu=33CH512MP508 ...` (see `config/targets/dspic33ch.mk`). The timing-critical
  NVM unlock and the program-space table reads should then use the XC16 intrinsics
  (`__builtin_write_NVM`, `__builtin_tblrdl/h`, `TBLPAG`) instead of the open-coded C here.

## Architecture notes (dsPIC vs ARM/AVR/RISC-V)

- **Vectors / reset:** an Interrupt Vector Table (IVT) sits at the bottom of program flash;
  reset is a `GOTO` to the startup. No ARM vector table, no VTOR. The XC16 `crt0` sets the
  stack (`SPLIM`/`W15`) and data/PSV pages, then calls `main()` → we hand off to `bl_main()`.
- **Flash (NVMCON model):** erase by **page** (512 instruction words), write by **row**
  (128 instruction words). Target address is split across **NVMADRU:NVMADR** (24-bit PC);
  the row image is sourced from RAM via **NVMSRCADR** (the flat dsPIC33CH variant — classic
  parts instead fill the write latch via `TBLWTL/TBLWTH` with `TBLPAG`). Every program/erase
  is armed by the **NVMKEY unlock**: write `0x55`, then `0xAA`, then set `NVMCON.WR` — these
  three steps must be uninterrupted (XC16: `__builtin_write_NVM()`).
- **Word view:** program memory is 24-bit words at even PC addresses; the host `.hex`
  carries each as 4 bytes (low 16 bits + a phantom byte reading 0). The HAL/host treat
  program space as a stream of 4-byte words (`DSP_FLASH_BYTES_PER_WORD = 4`).
- **UART:** dedicated UART1 (`U1MODE/U1STA/U1TXREG/U1RXREG/U1BRG`), polled, BRGH high-speed.
  Pin routing is via **PPS** (`RPINRx/RPORx`) — a board-specific TODO (needs IOLOCK unlock).
- **GPIO:** `TRISx`/`LATx`/`PORTx` for the status LED.
- **Jump to app:** no vector relocation; call the application's reset-`GOTO` address.

## Dual-core (master only)

The dsPIC33CH carries a **master** core and a **slave** core with separate flash panels.
This bootloader runs on and programs **only the master**. The master normally releases the
slave at runtime (MSI / `S1CON`), and the slave has its own program image; programming the
slave panel is **out of scope** and left as a documented TODO. We never start the slave.

## Target part

`dspic33ch512mp508` (master core: 512 KB program flash, USB). Other dsPIC33CH variants
(MP503/MP505, smaller flash, no-USB) differ in flash size / peripheral instances — add
per-part configs.

## Files

```
src/dspic/
├── regs/dspic33ch_regs.h              minimal UNVERIFIED SFR map (NVM/UART/PORT)
├── startup_dspic33ch.c                crt0 → bl_main()
├── hal_dspic33ch.c                    hal.h impl: memmap, flash, led, jump (master only)
├── app_transport_dspic33ch.c          bl_setup_transport() → UART1
└── driver/
    ├── nvm/driver_nvm_dspic33ch.{c,h} NVMCON erase-page / write-row + NVMKEY unlock
    ├── uart/driver_uart_dspic33ch.{c,h} UART1 polled transport
    └── gpio/driver_gpio_dspic33ch.{c,h} status LED
```

# PIC18 (PIC18F46K50) port — Microchip 8-bit, USB-capable

A new ISA family: **Microchip PIC18** — 8-bit, Harvard, accumulator-based, **not** AVR
and **not** ARM. Like every other port it follows the 3-layer architecture: the
arch-agnostic core/library (layer B) and personalities (layer C) are reused unchanged;
only this driver layer (layer A) is PIC18-specific.

Target part: **PIC18F46K50** — 32 KB program flash, EUSART, USB device. The bootloader
uses the **EUSART** as its transport (not USB), matching the other serial ports.

## ⚠️ Status: written, NOT compiled/verified here

- Microchip's **XC8** compiler is **not installed** on this machine
  (`which xc8-cc xc8` → nothing). So this port is **excluded from the gcc build sweep**;
  its register definitions in `regs/pic18f46k50_regs.h` are a **minimal, UNVERIFIED**
  transcription from the PIC18F46K50 datasheet (DS30000684).
- This mirrors the existing AT32UC3 port (`src/at32uc3/`), which is likewise
  "written, toolchain-absent, unverified".
- To build & verify: install **XC8** and build with its (non-gcc) CLI, e.g.
  `xc8-cc -mcpu=18F46K50 -D__XC8 ...` (see `config/targets/pic18f46k50.mk`). With
  `-D__XC8` defined, `pic18f46k50_regs.h` steps aside and `#include <xc.h>` provides the
  real SFRs, and the table-engine intrinsics (`__asm("TBLRD*")`, `TBLWT*+`, `RESET`)
  become live instead of stubs.

## Architecture notes (PIC18 vs ARM/AVR)

- **No memory-mapped program flash.** Reads and writes go through the *table engine*:
  `TBLPTR` (TBLPTRU:H:L, 21-bit) points into program memory, `TABLAT` is the data byte,
  and the `TBLRD`/`TBLWT` instructions move bytes (optionally post-incrementing TBLPTR).
- **Self-program (driver_flash_pic18.c):**
  1. Point `TBLPTR` at the target block.
  2. *Erase:* `EECON1 = EEPGD|WREN|FREE`, then the unlock + WR pulse → erases a 64-byte block.
  3. *Write:* `TBLWT*+` to fill the 64-byte holding latches, then `EECON1 = EEPGD|WREN`
     and the unlock + WR pulse programs the whole block in one shot.
  4. **Unlock sequence (mandatory):** with interrupts disabled, `EECON2 = 0x55`,
     `EECON2 = 0xAA`, then set `EECON1.WR`. Hardware ignores `WR` without this exact pair,
     and ignores it entirely if an interrupt fires mid-sequence — hence GIE is cleared.
  Granularity on the K50: **erase block = 64 B, write block = 64 B.**
- **EUSART (driver_eusart_pic18.c):** async 8N1, `BRG16|BRGH`, divisor = Fosc/(4·baud)−1.
  TX=RC6, RX=RC7. Sticky `RCSTA.OERR` is cleared by toggling `CREN`.
- **GPIO:** TRIS (direction) + LAT (output latch) on PORTB for the status LED.
- **Vectors / jump to app:** reset at `0x0000`, high/low interrupt at `0x0008`/`0x0018`
  (fixed by the core, no relocation). The bootloader lives at the bottom of flash; the
  application is built relocated above the reserved bootloader region (`BL_APP_BASE`),
  with its own reset/interrupt vectors shifted there (or the bootloader's low vectors
  forward to the app's). `hal_jump_to_app()` performs an indirect call to the app's
  reset entry.
- **Reset:** classic PIC18 has no software-reset SFR; XC8's `__asm("RESET")` instruction
  is used (stubbed to a trap loop without a toolchain).

## Files

```
src/pic18/
├── README.md                          ← this file
├── regs/pic18f46k50_regs.h            ← minimal SFR header (or <xc.h> under -D__XC8)
├── startup_pic18.c                    ← main() → bl_main()
├── hal_pic18.c                        ← hal.h implementation
├── app_transport_pic18.c              ← bl_setup_transport() → EUSART
└── driver/
    ├── flash/driver_flash_pic18.{c,h} ← TBLWT + EECON self-program
    ├── eusart/driver_eusart_pic18.{c,h}
    └── gpio/driver_gpio_pic18.{c,h}
```

Other PIC18 "xxK50" parts (18F24K50/25K50/26K50/45K50) share the same EUSART / table /
EECON model and differ mainly in flash size — add per-part configs as needed.

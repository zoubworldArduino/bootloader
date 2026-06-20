# AT32UC3 (AVR32) port — directive #57

A 4th ISA: **AVR32 UC3** (32-bit, big-endian, RISC — not ARM, not 8-bit AVR). This port
follows the same 3-layer architecture: the arch-agnostic core/library are reused; only
this driver layer is AVR32-specific.

## ⚠️ Status: written, NOT compiled/verified here
- `avr32-gcc` is **not installed** and the Atmel **AVR32 / AT32UC3 device headers** (from
  the AVR32 ASF) are **not present** on this machine. So this port is **excluded from the
  build sweep** and its register definitions in `uc3_regs.h` are a **minimal, UNVERIFIED**
  best-effort transcription from the AT32UC3A datasheet.
- To build & verify: install the legacy **Atmel AVR32 GNU Toolchain** (`avr32-gcc`) and the
  **AVR32 ASF headers** (`<avr32/io.h>`, the AT32UC3xxx part header), then replace
  `uc3_regs.h` with `#include <avr32/io.h>` and `make TARGET=at32uc3a0512`.

## Architecture notes (AVR32 UC3 vs ARM/AVR)
- **Exceptions:** EVBA register (no ARM vector table, no VTOR). Reset jumps to flash start;
  the AVR32 `crt0` sets up the stack and calls `main()` → we hand off to `bl_main()`.
- **Flash:** FLASHC controller — write the page buffer (mapped flash writes), then issue
  `FCMD = FKEY(0xA5)|PAGEN|CMD(WP)`, poll `FSR.FRDY`. Page = 512 B on UC3A.
- **USART:** dedicated USART peripheral (CR/MR/CSR/RHR/THR/BRGR), CSR.RXRDY/TXRDY.
- **GPIO:** per-port GPIO blocks (GPER/ODER/OVRS/OVRC) for the status LED.
- **Jump to app:** branch to the application's reset address (no VTOR relocation).

## Target part
`at32uc3a0512` (AVR32 UC3A, 512 KB flash @ 0x80000000, 64 KB SRAM). Other UC3 (A1/B/C/L)
differ in memory/peripheral instances — add per-part configs.

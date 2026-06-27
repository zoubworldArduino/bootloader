# AT32UC3 (AVR32) port — directive #57

A 4th ISA: **AVR32 UC3** (32-bit, big-endian, RISC — not ARM, not 8-bit AVR). This port
follows the same 3-layer architecture: the arch-agnostic core/library are reused; only
this driver layer is AVR32-specific.

## Status: COMPILES + LINKS (avr32-gcc 4.4.7), HW-unverified
- Built with the legacy **Atmel AVR32 GNU Toolchain 3.4.2** (`avr32-gcc 4.4.7`) at
  `/home/pierre/avr32/install-3.4.2/bin`. That toolchain ships **no AVR32 ASF/device
  headers** (`<avr32/io.h>` absent), so the port keeps the hand-written `uc3_regs.h`;
  its FLASHC/USART/GPIO addresses were cross-checked against the AT32UC3A datasheet
  (USART0 @ 0xFFFF1400, FLASHC @ 0xFFFE0000, GPIO @ 0xFFFF1000, 0x100 port stride) and
  needed **no fixes**.
- Build path (not in the gcc `make` sweep — `-mpart=uc3a0512` selects the device):
  `scripts/build_avr32.sh [blhex|arduino]`. The `make TARGET=at32uc3a0512` flow also
  works when `avr32-gcc` is on `PATH`. text(blhex)=~5.2 KB, fits the 8 KB boot region.
- The `-mpart` device flow auto-pulls the bundled **crt0** (sets EVBA/stack, copies
  `.data`, clears `.bss`, calls `main`) and the **device linker script** (`.reset` +
  `.text` @ flash 0x80000000, SRAM @ 0x00000000) — no hand-written `.ld` needed.
- **Still HW-unverified** (no board): PM clock tree (`BL_UART_MCK`), USART pin peripheral
  mux, board LED port/pin, and FLASHC page-buffer clear before Write-Page.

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

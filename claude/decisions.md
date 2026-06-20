# Design decisions

> Structuring choices for the project.

## Decisions made

### D1 — Target MCUs → **Generic, multi-target** ✅ (2026-06-19)
One portable codebase producing per-target binaries, across two ISAs:

| Board / family | MCU | Core | ISA | Flash write driver |
|---|---|---|---|---|
| Arduino Uno | ATmega328P | AVR | AVR 8-bit | SPM (boot section) |
| Arduino Mega | ATmega2560 | AVR | AVR 8-bit | SPM (boot section) |
| AT90CAN128 | AT90CAN128 | AVR | AVR 8-bit | SPM (boot section) — on-chip CAN |
| AT90USB1287 | AT90USB1287 | AVR | AVR 8-bit | SPM (boot section) — USB device |
| Arduino Due | SAM3X8E | Cortex-M3 | ARMv7-M | EEFC |
| Arduino Zero | SAMD21 | Cortex-M0+ | ARMv6-M | NVMCTRL |
| ATSAMC21 | SAMC21 | Cortex-M0+ | ARMv6-M | NVMCTRL |
| ATSAMD21 | SAMD21 | Cortex-M0+ | ARMv6-M | NVMCTRL |
| ATSAML11 | SAML11 | Cortex-M23 | ARMv8-M (TrustZone) | NVMCTRL |
| PIC32CK* | PIC32CK | Cortex-M33 | ARMv8-M | NVMCTRL-class |
| PIC32CZ* | PIC32CZ | Cortex-M33 | ARMv8-M | NVMCTRL-class (ECC flash) |

**Implication:** no single binary spans AVR + ARM. "Generic" = common core +
per-arch/per-MCU porting layer (HAL). See `spec.md` for architecture.

## To decide

| # | Decision | Options | Status |
|---|---|---|---|
| D2 | **Transport** | **MULTI-transport, config-selectable** ✅: USART, SPI, I2C, CAN, LIN, USB (directive #6). Pluggable via Transport Abstraction Layer. UART = bring-up default. | ✅ resolved |
| D3 | **Wire protocol / app personalities** | **Pluggable applications** (directive #10): Arduino-proto, STK500(v2), SAM-BA, DFU, UF2, custom — selectable per build via config. Protocol layer stays abstract; each personality lives in the application layer. | ✅ resolved (multi-personality) |
| D4 | **BL entry trigger** | double-tap reset · GPIO button · magic RAM value · invalid app · serial autobaud knock | ⏳ |
| D5 | **Security** | none · CRC integrity · signature | ⏳ proposed: CRC first |
| D6 | **Image format on the wire** | Intel HEX · raw bin + addr · custom | ⏳ |

## Notes

- UART is the only transport common to **all** listed targets (AVR has no USB;
  several SAM/PIC32 have USB). → start with UART, add USB CDC for capable MCUs.
- AVR bootloaders live in a fuse-defined boot section and use the SPM instruction;
  ARM Cortex-M relocate VTOR and use a peripheral flash controller. The porting
  layer must abstract exactly these two mechanisms.
- ARMv8-M targets (SAML11 M23, PIC32CK/CZ M33) may involve TrustZone / security
  extensions — treat as an advanced port, get M0+/M3 working first.

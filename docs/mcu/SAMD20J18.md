# ATSAMD20J18

> Worked example for the per-MCU format (directive #50). Values from the SAMD20
> datasheet + the vendored CMSIS `pio/`/`instance/` headers in `src/samd20/cmsis`.

## Summary
| Field | Value |
|---|---|
| Core / clock | ARM Cortex-M0+ @ up to 48 MHz (ARMv6-M) |
| Flash / SRAM | 256 KB / 32 KB |
| Package ("J") | **64-pin** TQFP (10×10, 0.5 mm) and 64-pin QFN |
| Supply (VDD) | **1.62 – 3.63 V** (single supply; internal 1.2 V core reg) |
| 5 V tolerant | No |
| GPIO | up to ~52 (PA00–PA31, PB00–PB17 subset on 64-pin) |
| Comm IP | **6× SERCOM** (each UART/SPI/I2C); no USB; no CAN |
| Other | 8× TC (16-bit), ADC 12-bit, AC, DAC 10-bit, EIC, RTC, WDT |
| Flash write IP | NVMCTRL **U2207** (page 64 B / row 256 B), BOOTPROT fuse |
| Debug | SWD (SWCLK/SWDIO on PA30/PA31) |

## Power / reset pins (64-TQFP) — routing anchors
| Signal | Pin(s) |
|---|---|
| VDDIO / VDDIN | multiple (see datasheet table 7-1) |
| VDDCORE | 1.2 V core reg output (decoupling) |
| GND | multiple |
| RESET (active low) | dedicated |
| SWCLK / SWDIO | PA30 / PA31 |

## Bootloader-relevant pinout (default UART choice)
| Function | Pin | SERCOM/PAD | PMUX |
|---|---|---|---|
| UART TX (our config) | PA22 | SERCOM3 / PAD0 | C |
| UART RX (our config) | PA23 | SERCOM3 / PAD1 | C |
| Status LED (XPro) | PA14 | — | GPIO |

Each SERCOM has several pin options (PMUX C/D on different ports), enabling the
autoprobe multi-pin scheme (Q3). Full PA/PB alternate-function table: TODO — extract from
`pio/samd20j18.h` (PMUX A..H per pin).

## Compatibility note
64-pin "J" footprint shared with SAMD21J / SAMC21J / SAML21J / SAML22J / SAMDA1J — same
package and largely same pinout; see `compatibility.md`. Supply differs for SAMC21
(2.7–5.5 V), so a shared board must target the common 2.7–3.63 V window if SAMC21 is in
the set.

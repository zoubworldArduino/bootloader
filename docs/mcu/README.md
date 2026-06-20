# Per-MCU hardware docs & PCB drop-in compatibility (directive #50)

Goal: for every target MCU, capture **package, pinout, alternate functions, supply** in a
uniform Markdown, then compare them in `compatibility.md` to find MCUs that are
**footprint + pinout + supply + alt-function compatible** — i.e. that can be placed, by
choice, on the **same PCB routing** (one board, swappable MCU).

## One file per MCU — template

```
# <PART>
- Core / max clock / ISA
- Flash / SRAM
- Package(s): pin count, body, pitch
- Supply: Vdd range, brown-out
- GPIO count, 5 V tolerance
- Comm IP: SERCOM/USART/SPI/I2C/CAN/USB count
- Pinout table: pin → default + alt functions (PMUX A..H), power/reset pins
- Bootloader-relevant: flash write IP+version, boot protection, UART/USB pins, SWD
- Notes / errata affecting routing
```

## Compatibility axes (for `compatibility.md`)
1. **Footprint**: same package + pin count + pitch (e.g. 64-TQFP 0.5 mm).
2. **Power map**: VDD/VSS/VDDCORE/VDDIO/reset on the same physical pins.
3. **Supply range overlap**: a common Vdd window across the candidate set.
4. **Pinout**: GPIO and key peripherals reachable on the same pins.
5. **Alt-function**: the chosen UART/SPI/I2C/SWD land on the same pins/mux.

A board is "universal" for a set if axes 1–2 match and 3–5 overlap for the needed signals.

## Known good basis (Microchip SAM)
Same-pin-count SAM D20/D21/DA1/C21/L21/L22 are largely **pin-compatible by design** →
strong candidates for a shared PCB (mind supply: SAMC21 2.7–5.5 V vs D/L 1.62–3.63 V).

## Status
- [x] template + matrix skeleton + SAMD20J18 (worked example)
- [ ] populate all target MCUs (TODO — see todo.md)

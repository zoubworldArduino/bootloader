# MCU drop-in compatibility matrix (directive #50)

Goal: identify MCU sets that share **footprint + power map + supply overlap + pinout +
alt-functions**, so one **PCB routing** can host different MCUs by choice. Populate as
per-MCU docs are filled. Status: skeleton + first groups.

## Candidate "universal board" groups

### G1 — Microchip SAM, 64-pin "J" (TQFP/QFN, 0.5 mm)
| Part | Core | Flash/RAM | Supply | USB | CAN | Notes |
|---|---|---|---|---|---|---|
| SAMD20J18 | M0+ | 256/32 | 1.62–3.63 | no | no | reference |
| SAMD21J18 | M0+ | 256/32 | 1.62–3.63 | yes | no | pin-compat, adds USB |
| SAMDA1J | M0+ | 256/32 | 1.62–3.63 | yes | no | automotive D21 |
| SAMC21J18 | M0+ | 256/32 | **2.7–5.5** | no | yes(CAN) | supply differs! |
| SAML21J18 | M0+ | 256/40 | 1.62–3.63 | yes | no | low-power |
| SAML22J | M0+ | 256/32 | 1.62–3.63 | no | no | segment-LCD |
**Verdict:** footprint + power map align by Microchip design. Common supply window if
SAMC21 included = **2.7–3.63 V**. UART/SWD pins align → a single board can carry any of
these with the bootloader, MCU chosen at assembly. ✅ strong candidate.

### G2 — Microchip SAM 48-pin "G" / 32-pin "E"
- [ ] SAMD20G/E, SAMD21G/E, SAMC21G/E, SAML21G/E — same idea, smaller pin counts.

### G3 — STM32 (LQFP shared lines)
- [ ] STM32F407 vs STM32G431 differ in package/pin count → separate groups; within a
      family ST keeps pin-compat lines (e.g. F4 64/100-pin). TODO per package.

### G4 — AVR Dx (compatible pin counts)
- [ ] AVR DA/DB/DD/EA/EB in 28/32/48-pin — Microchip designs these pin-compatible across
      DA/DB at equal pin counts. TODO.

## Axes checklist per group (fill when documented)
| Axis | G1 |
|---|---|
| Same footprint/pitch | ✅ 64-TQFP 0.5 |
| Power/reset pin map | ✅ |
| Supply overlap | ✅ 2.7–3.63 V (or 1.62–3.63 without SAMC21) |
| GPIO/peripheral pinout | ✅ (mostly) |
| UART/SWD alt-func pins | ✅ |

## TODO
- [ ] Fill per-MCU docs (package drawing ref, full PMUX tables) for all targets
- [ ] Decide reference board(s): one per compatible group (G1 first)
- [ ] Cross-check errata that move/repurpose pins

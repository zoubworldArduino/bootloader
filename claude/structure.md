# Project structuring

> Target tree and conventions. Evolves with the project.

## Current tree

```
bootloader/
├── claude/              ← my logbook (this directory)
│   ├── README.md
│   ├── usercommand.md
│   ├── workflow.md
│   ├── methods.md
│   ├── structure.md
│   └── decisions.md
├── spec.md              ← specification (source of truth, fed by directives)
├── todo.md              ← implementation plan / task list (derived from spec)
├── unit-test.md         ← unit tests documentation
├── test.md              ← system/global tests documentation
└── .claude/             ← Claude Code harness config (separate)
```

Release-time files (created on `release` request): `readme.md`, `revision.md`.

## Source tree convention (directives #15/#16/#17 — 3 layers)

> Note (2026-06-20): `include/` and `linker/` were moved under `src/` →
> `src/include/` and `src/linker/`. Build flags use `-Isrc/include` and
> `LINKER := src/linker/<name>.ld`.

```
bootloader/
├── src/include/                          ← (cross-layer) common interfaces
│   ├── bl_types.h    bl_status.h
│   ├── hal.h                             ← driver-layer common API (per-MCU)
│   ├── transport.h                       ← transport driver interface (TAL)
│   ├── bl_protocol.h                     ← protocol-layer abstract API
│   └── bl_app.h                          ← application personality interface
│
├── src/
│   ├── <CPU>/                            ← (A) DRIVER LAYER, per CPU
│   │   ├── driver/<IP>/driver_<ip>_<ver>.{c,h}   ← per peripheral IP + version
│   │   └── startup/                      ← vector table, Reset, clock bring-up
│   │       e.g. samd21/driver/nvmctrl/driver_nvmctrl_U2207.c   (Microchip → U code)
│   │            samd21/driver/sercom/driver_sercom_U2201.c
│   │            samd21/driver/port/driver_port_U2210.c
│   │
│   ├── library/<protocol>/*.{c,h}        ← (B) PROTOCOL LAYER (reusable protocols)
│   │       crc, hexparse, stk500, samba, xmodem, dfu, uf2, hid,
│   │       isotp, uds, canopen, modbus, xcp, mcuboot
│   │
│   └── app/<personality>/*               ← (C) APPLICATION LAYER (behaviors)
│           arduino, stk600, samba, dfu, uf2, hid
│
├── config/targets/<name>.{mk,h}          ← per-target selection (MCU/transport/pins)
├── linker/                               ← per-CPU linker scripts
├── build/                                ← artifacts (.o/.elf/.bin/.hex)
├── extern/                               ← third-party references (study only)
├── claude/                               ← logbook
├── spec.md todo.md unit-test.md test.md  ← workflow driver files
└── Makefile
```

### IP-version naming (driver layer)

`driver_<ip>_<ver>.c` where `<ver>` = the **real vendor IP version code**. For Microchip
that is the `Uxxxx` module code from the CMSIS-Atmel `component/<ip>.h` (answer to Q1).
Other vendors keep their own scheme. A given IP version may be shared by several CPUs →
the same driver file is reused across those CPUs.

| IP (SAMD21) | Microchip code | Driver file |
|---|---|---|
| sercom | U2201 | `src/samd21/driver/sercom/driver_sercom_U2201.c` |
| nvmctrl | U2207 | `src/samd21/driver/nvmctrl/driver_nvmctrl_U2207.c` |
| port | U2210 | `src/samd21/driver/port/driver_port_U2210.c` |
| gclk | U2102 | `src/samd21/driver/gclk/driver_gclk_U2102.c` |
| pm | U2206 | `src/samd21/driver/pm/driver_pm_U2206.c` |
| sysctrl | U2100 | `src/samd21/driver/sysctrl/driver_sysctrl_U2100.c` |
| eic | U2217 | `src/samd21/driver/eic/driver_eic_U2217.c` |
| wdt | U2203 | `src/samd21/driver/wdt/driver_wdt_U2203.c` |
| usb | U2222 | `src/samd21/driver/usb/driver_usb_U2222.c` |
| adc/dac/tc/tcc | U2204/U2214/U2212/U2213 | (as needed) |

## Build/work ordering (MANDATED — directives #18/#19/#20)

1. Tree → 2. APIs `*.h` (**libraries first, then drivers**) → 3. implement `*.c` last.

## Conventions

- Bare-metal C, style close to the Arduino/vendor reference sources.
- A Makefile drives everything: `make TARGET=<name>`, `size`, `flash`, `clean`.
- Build artifacts kept out of version control.
- Comments in place for a pedagogical project (the "why").
- Doc comments: Doxygen for C (at release time).

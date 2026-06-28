# PIC16F1 (PIC16F1xxxx enhanced mid-range) port — Microchip 8-bit, XC8

A new core within the Microchip family: **PIC16F1xxxx enhanced mid-range** — 8-bit,
Harvard, **14-bit program word**, distinct from the PIC18 (16-bit program word, table
engine) already ported. Like every other port it follows the 3-layer architecture: the
arch-agnostic core/library (layer B) and personalities (layer C) are reused unchanged;
only this driver layer (layer A) is PIC16F1-specific.

Built **REAL** with **XC8 v3.10 (free mode)** + the local **PIC16F1xxxx_DFP 1.29.444**.
This port is excluded from the gcc `make` sweep (XC8 has a Microchip device CLI); its
dedicated builder is `scripts/build_xc_pic16.sh` and it is wired into `scripts/build_xc.sh`.

## Wired parts (all REAL, one shared driver set)

| Part | Flash | UART flag PIR | TX1 PPS src | blhex program |
|---|---|---|---|---|
| PIC16F18446 | 16 KW | PIR3 | 0x0F | 3837 words (23.4%) |
| PIC16F13145 |  8 KW | PIR4 | 0x13 | 3837 words (46.8%) |
| PIC16F17146 | 16 KW | PIR4 | 0x13 | 3837 words (23.4%) |
| PIC16F18176 | 16 KW | PIR4 | 0x13 | 3837 words (23.4%) |
| PIC16F15244 |  4 KW | PIR1 | 0x05 | 3837 words (93.7%) |

All five share the **same** `src/pic16` drivers; only two SFR details diverge and are
routed by the per-part command-line define (`-D__PIC16F…__`) inside `regs/pic16f1_regs.h`:
the PIR register that carries `RC1IF`/`TX1IF`, and the PPS **output source code** that
drives the EUSART TX1 pin. Everything else (NVM engine, EUSART register naming, ports,
PPS input register) is uniform.

## Architecture notes (PIC16F1 vs PIC18 / ARM / AVR)

- **No memory-mapped program flash.** Reached only through the NVM controller:
  - `NVMADRH:NVMADRL` — 15-bit **word** address into program memory.
  - `NVMDATH:NVMDATL` — the 14-bit data word (`NVMDATH` carries the upper 6 bits).
  - `NVMCON1` — `RD` / `WR` / `WREN` / `FREE`(erase) / `LWLO`(load-latch-only) /
    `NVMREGS`(0 = program memory).
  - `NVMCON2` — unlock register.
  This is a **different self-program model from the PIC18** (which uses the
  `TBLPTR`/`TABLAT` table engine + `EECON1`/`EECON2`).
- **Self-program (`driver/flash/driver_flash_pic16.c`):** row = **32 words**.
  1. *Erase:* set `NVMADR` (word), `NVMCON1 = WREN|FREE`, unlock, `WR=1` → erases the row.
  2. *Write:* for each of the 32 words set `NVMADR`+`NVMDATH:L`, hold `LWLO=1` to stage it
     into a write latch (each latch load is itself an unlock+`WR` pulse), then **clear
     `LWLO` on the 32nd word** so its `WR` pulse programs the whole row in one shot.
  3. **Unlock sequence (mandatory):** `NVMCON2 = 0x55`, `NVMCON2 = 0xAA`, then set
     `NVMCON1.WR`. Hardware ignores `WR` without this exact pair, and ignores it if an
     interrupt fires mid-sequence — the bootloader never enables interrupts (GIE stays
     clear) so no save/restore is needed.
  The driver API works in **byte** addresses (Intel-hex convention, 2 bytes per 14-bit
  word) and converts to word addresses (`addr >> 1`); each word is
  `data[lo] | (data[hi] & 0x3F) << 8`.
- **EUSART (`driver/eusart/driver_eusart_pic16.c`):** async 8N1, `BRG16|BRGH`,
  divisor `SP1BRGH:SP1BRGL = Fosc/(4·baud) − 1`. TX = **RC6**, RX = **RC7**, connected
  through **PPS** (`RX1PPS ← RC7 = 0x17`; `RC6PPS ← TX1` source). Sticky `RC1STA.OERR`
  cleared by toggling `CREN`. The RX-ready / TX-empty flags live in a part-specific PIR
  (abstracted by `PIC16_UART_PIR`/`_RCIF`/`_TXIF`).
- **GPIO (`driver/gpio/driver_gpio_pic16.c`):** `ANSELx` (digital) + `TRISx` (direction)
  + `LATx` (output latch). Pin chosen by `config.h` (`BL_LED_*`).
- **Vectors / jump to app:** reset at `0x0000` (no relocation). The bootloader lives at
  the bottom of flash; the application is built relocated above the reserved region
  (`BL_APP_BASE`). `hal_jump_to_app()` emits a direct `pagesel`+`goto` to the app reset
  **word** address (`BL_APP_ENTRY_ASM`) — XC8 cannot call a computed program address.
- **Reset:** no software-reset SFR; XC8's `asm("reset")` instruction is used.

## REAL vs PLACEHOLDER (errata)

Everything below is REAL and verified against the DFP unless flagged.

- **SFR names / addresses:** REAL. Under `-DBL_XC8` the header defers to `<xc.h>`, so
  every SFR is the register-accurate DFP definition for `-mcpu`. The no-XC8 flat fallback
  (never built) uses **PIC16F18446** addresses only — UNVERIFIED for the other parts.
- **NVM unlock + LWLO row-program:** REAL (datasheet "Programming the Device" flow).
- **EUSART register set + baud divisor:** REAL.
- **UART flag PIR register + masks** (PIR3/PIR4/PIR1): REAL — taken from each part's DFP
  device header (`_PIRn_RC1IF_MASK` / `_PIRn_TX1IF_MASK`).
- **TX1 PPS output source code** (0x0F / 0x13 / 0x05): REAL — taken from each part's DFP
  `.PIC` EDC `VirtualPin name="TX1" ppsval=...`.
- **RX/TX pin choice RC6/RC7:** PLACEHOLDER-ish — a sane default present on every wired
  part's largest package. On low-pin-count packages those pins may not be bonded out;
  adjust `RX1PPS`/`RC6PPS`/`ANSELC`/`TRISC` in the driver (or lift them into `config.h`)
  for the actual board.
- **Status LED = RA2:** PLACEHOLDER — a reasonable default; set `BL_LED_*` in the target
  `config.h` to the real board LED.
- **`#pragma config` (CONFIG words):** **NOT emitted** — like the reference PIC18 port,
  the build lets XC8 fill the configuration words with their defaults (the Memory Summary
  shows `Configuration bits used 0`). For a board that must actually run, add a
  `#pragma config` block (oscillator/`RSTOSC`+`OSCFRQ` for the assumed 32 MHz Fosc,
  `WDTE=OFF`, `MCLRE`, `LVP`, `BOREN`, …) — field names are part-specific. **TODO.**
- **`BL_UART_FOSC = 32 MHz`:** assumes HFINTOSC at 32 MHz; must match the CONFIG/OSCFRQ
  actually programmed. Baud default 57600 8N1.
- **App region split** (`BL_APP_BASE`/`BL_REGION_SIZE`): 2 KW reserved (1 KW on the 4 KW
  15244) — sized to the current 3837-word image with headroom, not yet matched to a
  linker-enforced bootloader region. The app must be linked relocated to `BL_APP_BASE`.

## Build / verify

```
bash scripts/build_xc_pic16.sh blhex PIC16F18446   # or 13145/17146/18176/15244
bash scripts/build_xc.sh                            # aggregate XC free-mode runner
```

Remaining XC8 warnings are the **(520) "function never called"** dead-code notices plus
the autoprobe NULL-pointer advisory — these come from the **shared** core/library and are
**identical to the reference PIC18 port** (`scripts/build_xc_pic18.sh`). This port adds
no new warnings.

## Files

```
src/pic16/
├── README.md                            ← this file
├── regs/pic16f1_regs.h                  ← SFR header (<xc.h> under -DBL_XC8) + per-part switch
├── startup_pic16.c                      ← main() → bl_main()
├── hal_pic16.c                          ← hal.h implementation
├── app_transport_pic16.c                ← bl_setup_transport() → EUSART1
└── driver/
    ├── flash/driver_flash_pic16.{c,h}   ← NVMCON row-erase + LWLO latch self-program
    ├── eusart/driver_eusart_pic16.{c,h} ← EUSART1 async 8N1 over PPS RC6/RC7
    └── gpio/driver_gpio_pic16.{c,h}      ← status LED (ANSEL/TRIS/LAT)
```

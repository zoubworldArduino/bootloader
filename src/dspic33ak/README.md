# dsPIC33AK (Microchip dsPIC33A core) port

The **dsPIC33A core** — Microchip's *new-generation* 16-bit Digital Signal Controller.
This is **distinct from the dsPIC33CH/33C** already in `src/dspic/`: same vendor and the
"dsPIC" instruction family, but a different silicon generation with **32-bit SFRs**, a
**flat 24-bit linear program-flash space**, a **single core** (no master/slave), a **new
UART block**, and a **new NVM controller** (no NVMKEY 0x55/0xAA — uses NVMCON.LOCK / a
toolchain unlock builtin).

## Target families: two pin-compatible groups (16 devices, same core/drivers)

Same dsPIC33A core, same SFRs and the same drivers for both groups; they differ only in
package pin count (and thus board routing), never in the bootloader code. See
`docs/mcu/pinmux/pinout.md` for the VDD/GND/RESET maps.

### Group "TQFP/QFN-64-4" (64-pin, 8 devices): `dsPIC33AK{256,512}{MC,MPS}{206,506}`

| Device | Flash | DFP needed | Buildable here |
|---|---|---|---|
| dsPIC33AK256MC206 | 256 KB | dsPIC33AK-MC | ✅ (gld+header present) |
| dsPIC33AK256MC506 | 256 KB | dsPIC33AK-MC | ✅ |
| dsPIC33AK512MC206 | 512 KB | dsPIC33AK-MC | ✅ (default) |
| dsPIC33AK512MC506 | 512 KB | dsPIC33AK-MC | ✅ |
| dsPIC33AK256MPS206 | 256 KB | dsPIC33AK-**MPS** | ⛔ DFP not installed |
| dsPIC33AK256MPS506 | 256 KB | dsPIC33AK-**MPS** | ⛔ |
| dsPIC33AK512MPS206 | 512 KB | dsPIC33AK-**MPS** | ⛔ |
| dsPIC33AK512MPS506 | 512 KB | dsPIC33AK-**MPS** | ⛔ |

### Group "48p-2" (48-pin, 8 devices): `dsPIC33AK{256,512}{MC,MPS}{205,505}`

The 48-pin variants of the same family (suffix 205/505 instead of 206/506).

| Device | Flash | DFP needed | Buildable here |
|---|---|---|---|
| dsPIC33AK256MC205 | 256 KB | dsPIC33AK-MC | ✅ (gld+header present) |
| dsPIC33AK256MC505 | 256 KB | dsPIC33AK-MC | ✅ |
| dsPIC33AK512MC205 | 512 KB | dsPIC33AK-MC | ✅ |
| dsPIC33AK512MC505 | 512 KB | dsPIC33AK-MC | ✅ |
| dsPIC33AK256MPS205 | 256 KB | dsPIC33AK-**MPS** | ⛔ DFP not installed |
| dsPIC33AK256MPS505 | 256 KB | dsPIC33AK-**MPS** | ⛔ |
| dsPIC33AK512MPS205 | 512 KB | dsPIC33AK-**MPS** | ⛔ |
| dsPIC33AK512MPS505 | 512 KB | dsPIC33AK-**MPS** | ⛔ |

The **MC** parts (Motor Control) of both groups ship in the installed
**dsPIC33AK-MC_DFP 1.4.172**. The **MPS** parts need the separate **dsPIC33AK-MPS DFP**
(not installed) — they are wired into `dspic33ak_regs.h` and become buildable the moment
that DFP is dropped in.

## Build (REAL) — XC-DSC v3.31.01 free mode + local DFP

```
scripts/build_xc_dspic33ak.sh [APP] [DEVICE]
#   APP    = blhex (default) | arduino
#   DEVICE 64-pin = 33AK512MC206 (default) | 33AK256MC206 | 33AK512MC506 | 33AK256MC506
#   DEVICE 48-pin = 33AK512MC205 | 33AK256MC205 | 33AK512MC505 | 33AK256MC505
```

- compiler: `/opt/microchip/xc-dsc/v3.31.01/bin/xc-dsc-gcc` (+ `xc-dsc-bin2hex`,
  `xc-dsc-size`), an XC16-lineage GCC 8.3.1, used in **free mode**.
- DFP: `/opt/microchip/mplabx/v6.30/packs/Microchip/dsPIC33AK-MC_DFP/1.4.172/xc16`,
  passed via `-mdfp=<DFP>`; it supplies `<xc.h>` and the device `.gld` linker scripts.
- the device `.gld` (`support/dsPIC33A/gld/p33AK<part>.gld`) is passed **explicitly**
  (`-Wl,--script,...`) — otherwise the linker falls back to the generic 30Fxxxx script and
  fails with `undefined symbol __reset`.
- ⚠️ the `-mcpu` name has **no "dsPIC" prefix**: `33AK512MC206` (not `dsPIC33AK512MC206`).

The build is excluded from the gcc `make TARGET=` sweep (Microchip CLI), exactly like the
dsPIC33CH / PIC32-MIPS ports — it has its own dedicated script.

## Architecture notes (dsPIC33A vs dsPIC33CH)

- **SFRs are 32-bit.** The device header types every SFR `volatile uint32_t __sfr__`.
- **Flat 24-bit program flash.** Reset vector @ `0x800000`, IVT @ `0x800004` (`0xFFC`),
  user program @ `0x801000`. The XC-DSC `crt0` owns reset/IVT and calls `main()` →
  `bl_main()`. No NVMADRU split: the full address is in `NVMADR` (24-bit).
- **NVM:** erase by **page**, program by **row** (RAM image via `NVMSRCADR`) or quad-word
  (`NVMDATA0..3`). The operation is `NVMCON.NVMOP`, armed by `WREN`, started by `WR`. The
  dsPIC33A unlock is **not** the dsPIC33CH NVMKEY 0x55/0xAA — under XC-DSC it is the NVM
  builtin (`__builtin_write_NVM()`), which the real build should use for the WR arming.
- **UART:** the *new* block — `UxCON` (MODE/RXEN/TXEN/ON), `UxSTAT` (TXMTIF/RXBE/TXBF),
  `UxBRG`, `UxRXB`, `UxTXB` — **not** the legacy `U1MODE/U1STA`. Polled.
- **GPIO:** `TRISx`/`LATx`/`PORTx` for the status LED (PORTA by default).
- **Word view:** each 24-bit instruction word is carried in the host `.hex` as 4 bytes
  (low 16 bits + phantom 0); the bootloader treats program space as a 4-byte-word stream.

## ⚠️ Hardware-plausible, not silicon-verified (TODO HW)

The port **compiles and links** with XC-DSC (SFR names verified against the device
header `p33AK512MC206.h`). The following are documented as **TODO HW** — confirm against
the dsPIC33AK family reference manual before trusting on silicon:

- exact `NVMOP[3:0]` encodings for page-erase / row-write / quad-word;
- the precise dsPIC33A NVM **unlock** sequence (use the XC-DSC NVM builtin);
- program-space **table read** (`__builtin_tblrdl/h`) for `nvm_dspic_read`;
- clock tree / PLL bring-up for `BL_UART_FCY`;
- UART **PPS** pin routing (`RPINRx`/`RPORx` + IOLOCK) and the **LED pin** (`BL_LED_BIT`).

## Files

```
src/dspic33ak/
├── regs/dspic33ak_regs.h               <xc.h> under BL_XC_DSC + flash geometry (outside #if)
├── startup_dspic33ak.c                 crt0 → bl_main()
├── hal_dspic33ak.c                     hal.h impl: memmap, flash, led, jump (single-core)
├── app_transport_dspic33ak.c           bl_setup_transport() → UART1
└── driver/
    ├── nvm/driver_nvm_dspic33ak.{c,h}  NVMCON erase-page / write-row + unlock
    ├── uart/driver_uart_dspic33ak.{c,h} new-block UART1 polled transport
    └── gpio/driver_gpio_dspic33ak.{c,h} status LED
```
```
config/targets/dspic33ak/config.h       app/region/LED/Fcy/baud
config/targets/dspic33ak.mk              documented per-target build vars (real path = script)
scripts/build_xc_dspic33ak.sh            REAL XC-DSC build (objs → link with device .gld)
```

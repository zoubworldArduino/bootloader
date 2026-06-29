# PIC24F / PIC24H / PIC24E (Microchip 16-bit) port

The **MCU sibling of dsPIC33**: same XC16 toolchain, same Harvard 24-bit word-addressed
program flash, same **NVMCON** flash controller armed by the **NVMKEY 0x55/0xAA** unlock,
same **UART1** IP — it differs from a dsPIC DSC only by lacking the DSP engine, which a
bootloader never uses. So this port reuses the arch-agnostic core/library unchanged and
mirrors `src/dspic/` one-to-one; only the driver layer + regs are PIC24-specific.

## Status: built REAL with XC16 v2.10 (free mode), NOT silicon-verified

Each part below compiles + links with `xc16-gcc -mcpu=<PART>` against its bundled
`p<PART>.gld`, with zero warnings beyond the shared-core set. Functional behaviour (NVM
unlock timing, TBLWT latch fills, PPS pin routing, clock tree) is **UNVERIFIED** and
marked TODO — identical caveat to the dsPIC33CH port. The hand-written
`regs/pic24_regs.h` is the build path; on a full port replace it with `#include <xc.h>`
(guarded by `BL_XC_DSC`) and use the XC16 intrinsics (`__builtin_write_NVM`,
`__builtin_tblwtl/h`, `TBLPAG`, `__builtin_tblrdl/h`).

## Sub-family divergence (read from the DFP `.PIC`)

| | PIC24F / PIC24H (legacy map) | PIC24E (newer map) |
|---|---|---|
| NVMCON | `0x0760` | `0x0728` |
| NVMKEY | `0x0766` | `0x072E` |
| NVMADR/NVMADRU | none — target = TBLPAG:Wn of last TBLWT | `0x072A` / `0x072C` |
| erase page | 512 instr words | 1024 instr words |
| program row | 64 instr words | 128 instr words |
| PORTD block | `0x02D2..` | `0x0E30..` |
| UART1 (U1MODE..U1BRG) | `0x0220..0x0228` | same |

PIC24F vs PIC24H are register-identical for the bootloader's needs (the dsPIC33F-class
silicon underneath PIC24H carries the same legacy NVM/UART/PORT map as PIC24FJ); they
differ only in max instruction clock (16 vs 40 MIPS) and total flash/RAM. PIC24E shares
the dsPIC33E silicon map. The `regs/pic24_regs.h` `#if defined(__PIC24E__)` split covers
all of it; `__PIC24F__` and `__PIC24H__` take the same branch.

All addresses come from the DFP `.PIC` files and the XC16 `gld`:
`PIC24F-GA-GB_DFP 1.10.375`, `PIC24F-DA-GB_DFP 1.4.231`, `dsPIC33F-GP-MC_DFP 1.4.235`
(PIC24HJ), `dsPIC33E-...-MU_DFP 1.6.297` (PIC24EP).

## Architecture notes (vs ARM/AVR/RISC-V)

- **Reset/vectors:** reset GOTO at PC=0, IVT at PC=4, user code from PC=0x200. No ARM
  vector table, no VTOR. XC16 `crt0` sets SPLIM/stack + data/PSV pages, calls `main()`
  → `bl_main()`. Single-core (unlike the dual-core dsPIC33CH — no slave panel).
- **Flash:** erase by page, program by row (sizes per family above). The row data is
  staged in the flash write latches via `TBLWTL/TBLWTH` (modeled here with a RAM row
  buffer). Every WR is armed by `NVMKEY=0x55; NVMKEY=0xAA; NVMCON.WR=1` uninterrupted.
- **Word view:** program memory is 24-bit words at even PC; the host `.hex` carries each
  as 4 bytes (low 16 + phantom 0). HAL treats program space as 4-byte words.
- **UART:** polled UART1, BRGH high-speed. On PPS parts (most PIC24FJ GA/GB, all PIC24E)
  the U1RX/U1TX pins need RPINRx/RPORx mapping (IOLOCK unlock) — a board-specific TODO.
- **Jump to app:** call the application's reset-GOTO address at `BL_APP_BASE`.

## Files

```
src/pic24/
├── regs/pic24_regs.h                  minimal UNVERIFIED SFR map, per-family #if
├── startup_pic24.c                    crt0 → bl_main()
├── hal_pic24.c                        hal.h impl: memmap, flash, led, jump
├── app_transport_pic24.c              bl_setup_transport() → UART1
└── driver/
    ├── nvm/driver_nvm_pic24.{c,h}     NVMCON erase-page / write-row + NVMKEY unlock
    ├── uart/driver_uart_pic24.{c,h}   UART1 polled transport
    └── gpio/driver_gpio_pic24.{c,h}   status LED
```

## Build

```
scripts/build_xc_pic24.sh blhex <PART>      # PART = the -mcpu suffix, e.g. 24FJ128GA006
```

## Parts

PIC24F: `24FJ64GA006 24FJ128GA006 24FJ256GA606 24FJ256GB206 24FJ256DA206 24FJ128GA202
24FJ512GA606` · PIC24H: `24HJ64GP206 24HJ128GP206 24HJ256GP206` · PIC24E:
`24EP256GP206 24EP512GP806`. (`PIC24FJ256GA206` was requested but has **no gld / no DFP**
in XC16 v2.10 — skipped; only its `GB206` sibling exists.) The GA110/GB/DA USB/graphics
variants differ only by peripherals the bootloader doesn't use.

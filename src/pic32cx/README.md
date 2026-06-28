<!-- SPDX-License-Identifier: Apache-2.0
     Copyright (c) 2026 zoubata <zoubata@yahoo.fr> -->
# src/pic32cx — Microchip PIC32CX-SG (Cortex-M4F) bootloader port

Bare-metal bootloader port for the **Microchip PIC32CX-SG** family (Cortex-M4F,
ARMv7E-M — the SAM-platform dual-core SG line; the bootloader runs on the main
Cortex-M4F). This is the **Cortex-M4F sibling** of the `src/pic32ck` / `src/pic32cz`
Cortex-M33 ports: same flat-IP model, same SAME54-generation SERCOM + U2409-style
**block-erase** NVMCTRL + PORT (U2210) / GCLK / MCLK / OSCCTRL peripherals. Only the
CPU core (M4F vs M33) and startup vector table differ, so this is a **separate tree**.

## Supported parts (shared drivers + regs header)
| Target | Core | Package | Flash | SRAM |
|---|---|---|---|---|
| `pic32cx1025sg61100` | Cortex-M4F | 100-pin TQFP/TFBGA | 1 MB @ 0x0 | 256 KB @ 0x20000000 |
| `pic32cx1025sg61128` | Cortex-M4F | 128-pin TQFP/TFBGA | 1 MB @ 0x0 | 256 KB @ 0x20000000 |

Both parts are the same `1025` die; only the package (pin count), `CPU_DEF`, linker
and `config.h` differ. They share `src/pic32cx/` drivers and the regs header verbatim.

## Build
```
make TARGET=pic32cx1025sg61100 APP=blhex
make TARGET=pic32cx1025sg61128 APP=blhex
```
Toolchain: `arm-none-eabi-gcc` (`-mcpu=cortex-m4 -mthumb`, soft-float ABI — the polled
bootloader does not use the FPU; ARM flags mirror `config/targets/atsame54p20a.mk`).
`core_cm4.h` is taken from the CMSIS-5 `cmsis/core5` tree.

## Files
- `startup_pic32cx.c` — ARMv7E-M vector table (classic fault set, **no** SecureFault),
  Reset_Handler, .data/.bss init, VTOR relocation to link base.
- `hal_pic32cx.c` — `hal_*` contract: memmap, flash erase/write/read, LED, reset,
  entry trigger, VTOR-based app jump.
- `app_transport_pic32cx.c` — muxes SERCOM0 USART pins, selects the flat USART driver.
- `cmsis/pic32cx_sg_regs.h` — minimal hand-written FLAT device header.
- `driver/{clock,nvmctrl,port,sercom}/` — flat register drivers.

## REAL vs PLACEHOLDER
The official **PIC32CX-SG61_DFP IS installed**, so this port uses **REAL** device data
read from the DFP (`atdf/PIC32CX1025SG61100.atdf` + CMSIS `component/` + `instance/`
headers + the DFP GCC linker scripts):

| Item | Status | Source |
|---|---|---|
| Flash/SRAM origin + size | **REAL** | DFP `pic32cx1025sg61100_flash.ld` (1 MB / 256 KB) |
| NVMCTRL base `0x41004000` + offsets + CMD (EB/WP/PBC/EP) + 8 KB block / 512 B page | **REAL** | DFP `component/nvmctrl.h`, `instance/nvmctrl.h` |
| PORT base `0x41008000`, 4 groups (PA..PD), reg offsets | **REAL** | DFP `component/port.h` |
| SERCOM0 base `0x40003000`, GCLK core id 7, APBA bit 12 | **REAL** | DFP base header + `instance/sercom0.h` + atdf APBAMASK |
| GCLK `0x40001C00` / MCLK `0x40000800` / OSCCTRL `0x40001000` bases + offsets (PCHCTRL@0x80, CHEN@6, STATUS@0x10, DFLLRDY@8) | **REAL** | DFP base header + `component/{gclk,mclk,oscctrl}.h` |
| UART pin/pad/mux: PA04 SERCOM0/PAD0 mux D, PA05 SERCOM0/PAD1 mux D | **REAL** | DFP `atdf` signals (`docs/mcu/pinmux/PIC32CX-SG61_DFP.md`) |
| SERCOM/PORT **bit field encodings** (CTRLA/CTRLB layout) | verified vs repo SAME54 component headers (same IP generation) | — |
| LED pin choice (PA15) | **convention** (no board LED in DFP); pin is valid on both packages | — |
| DFLL48M = 48 MHz open-loop reset clock | standard SAME5x reset clock assumption | — |

Toolchain-verified for a clean **compile + link** (`arm-none-eabi-gcc`, zero warnings);
**not** validated on silicon.

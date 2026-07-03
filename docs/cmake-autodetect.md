<!-- SPDX-License-Identifier: Apache-2.0
     Copyright (c) 2026 zoubata <zoubata@yahoo.fr> -->
# CMake toolchain auto-detection layer

`CMakeLists.txt` (repo root) is an **optional front-end added alongside the
Makefile** — it does not replace it. Its job is to **auto-detect the installed
cross-compiler suites** on the current machine and then drive the existing
`make TARGET=<t>` flow for the targets whose suite is present, skipping the rest
gracefully (same degrade-when-absent policy as `scripts/build_core.sh`).

The hand-maintained `config/targets/<t>.mk` files stay the single source of
truth for per-target metadata (CROSS, MCPU, source list, linker script). The
CMake layer **reuses that metadata** rather than re-expressing it.

## Usage

```sh
cmake -S . -B build/cmake        # configure: prints the detection report
cmake --build build/cmake        # build every detectable representative target
cmake --build build/cmake -t bl_report      # re-print the detection report only
cmake --build build/cmake -t bl_atsame51j20a # build one target
```

Produced ELFs land in the Makefile's usual tree: `build/<target>/bootloader_<app>.elf`
(`build/` is gitignored).

Options (pass with `-D` at configure time):

| Option | Default | Meaning |
|---|---|---|
| `BL_TARGETS` | `atsamd21g18a:arm; atsame51j20a:arm; atsamc21g18a:arm; atmega328p:avr` | `<target>:<suite>` list to register |
| `BL_APP` | `blhex` | personality (`APP=`) to build |
| `BL_TRANSPORT` | *(unset)* | optional `TRANSPORT=` override (e.g. `can`, `canfd`) |

Example — build the SAMC21 CAN-FD variant through CMake:

```sh
cmake -S . -B build/cmake -DBL_TARGETS="atsamc21g18a:arm" -DBL_TRANSPORT=canfd
cmake --build build/cmake
```

## How detection works

`bl_detect_suite(<KEY> <compiler-exe> [HINTS <glob> ...])`:

1. Globs each `HINTS` pattern into concrete dirs and runs `find_program` there
   first (`NO_DEFAULT_PATH`), so an off-`PATH` vendor install is preferred;
2. falls back to `PATH`;
3. on success sets `BL_HAVE_<KEY>=TRUE`, records the compiler path, and derives
   `BL_<KEY>_CROSS` — the `CROSS=` prefix (`<dir>/<tool>-`) handed to the
   Makefile when the tool is **off** `PATH` (empty when on `PATH`, so the `.mk`
   default is used unchanged);
4. on failure sets `BL_HAVE_<KEY>=FALSE` and the target is skipped.

Suites probed (from `toolchains.md` / the machine inventory in `~/CLAUDE.md`):

| KEY | compiler | where |
|---|---|---|
| `arm` | `arm-none-eabi-gcc` | PATH |
| `avr` | `avr-gcc` | PATH, or `~/avr8-gnu-toolchain-*/*/bin` (modern) |
| `riscv` | `riscv64-unknown-elf-gcc` | PATH |
| `avr32` | `avr32-gcc` | `~/avr32/install-*/bin` |
| `xtensa` | `xtensa-esp32-elf-gcc` | `~/.espressif/tools/xtensa-esp-elf/*/xtensa-esp-elf/bin` |
| `xc8` | `xc8-cc` | `/opt/microchip/xc8/*/bin` |
| `xc16` | `xc16-gcc` | `/opt/microchip/xc16/*/bin` |
| `xc32` | `xc32-gcc` | `/opt/microchip/xc32/*/bin` |
| `xcdsc` | `xc-dsc-gcc` | `/opt/microchip/xc-dsc/*/bin` |

> **XC suites** (`xc8/xc16/xc32/xcdsc`) are detected and reported, but Microchip
> compilers have GCC-incompatible CLIs and build via `scripts/build_xc_*.sh`,
> **not** the `make TARGET=` flow (see `toolchains.md`). The layer reports them
> for a complete picture; registering an XC target for the make-driver would be
> skipped/ineffective. Wiring the XC scripts into CMake is a possible follow-up.

## Extending

- **Add a target**: append `"<mcu>:<suite>"` to `BL_TARGETS` (or pass `-DBL_TARGETS=...`).
  Any target with a `config/targets/<mcu>.mk` and a detected suite is built; a
  missing `.mk` warns, a missing suite is silently skipped.
- **Add a suite**: add a `bl_detect_suite(<key> <exe> HINTS ...)` call and use
  `<key>` in a target entry. Off-`PATH` installs are handled automatically via
  the derived `CROSS=` override.

## Verified on this machine (2026-07)

Configure detected all 9 suites; `cmake --build` produced 4 ELFs via the Makefile:

| target | suite | how | text |
|---|---|---|---|
| `atsamd21g18a` | arm (PATH) | `make` | 3604 B |
| `atsame51j20a` | arm (PATH) | `make` | 3780 B |
| `atsamc21g18a` | arm (PATH) | `make` | 3572 B |
| `atmega328p` | avr (off-PATH) | `make CROSS=<modern-avr>` | 3866 B |

The `atmega328p` build exercises the off-`PATH` `CROSS=` override (modern
`avr-gcc` under `~/avr8-gnu-toolchain-*`). A target whose suite is absent (e.g.
`gd32vf103:msp430`) is reported under "skipped (no suite)" and omitted.

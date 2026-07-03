<!-- SPDX-License-Identifier: Apache-2.0
     Copyright (c) 2026 zoubata <zoubata@yahoo.fr> -->
# GNU autoconf toolchain auto-detection layer

`configure.ac` (repo root) is the **GNU autoconf equivalent** of the CMake layer
in `CMakeLists.txt`. Both are **optional front-ends added alongside the
Makefile** — neither replaces it, and this one does not touch it. They detect the
same nine cross-compiler suites installed on this machine and then drive the
existing `make TARGET=<t>` flow, skipping absent suites gracefully (same
degrade-when-absent policy as `scripts/build_core.sh`).

The hand-maintained `config/targets/<t>.mk` files stay the single source of truth
for per-target metadata (`CROSS`, `MCPU`, source list, linker script). `configure`
**reuses that metadata** — in particular it reads each target's own `CROSS` prefix
back out of the `.mk` — rather than re-expressing it.

## Usage

```sh
autoreconf -i                 # (or: autoconf) -> generates ./configure
./configure                   # detect suites; write config.mk + Makefile.detected
make -f Makefile.detected                      # build the configured default target
make -f Makefile.detected TARGET=atmega328p    # build any other target (auto CROSS)
make -f Makefile.detected report               # re-print the detection report
make -f Makefile.detected TARGET=x size        # forward size/clean to ./Makefile
```

Produced ELFs land in the Makefile's usual tree:
`build/<target>/bootloader_<app>.elf` (`build/` is gitignored).

`configure` options:

| Option | Default | Meaning |
|---|---|---|
| `--with-target=MCU` | `atsamd21g18a` | default `TARGET=` for `Makefile.detected` |
| `--with-app=APP` | `blhex` | default personality `APP=` |

`TARGET` / `APP` can also be overridden per-invocation on the `make -f
Makefile.detected` command line, so a single `./configure` run can build any
target.

## How detection works

`m4/bl_detect.m4` defines `BL_DETECT_SUITE(KEY, EXE, [GLOB-HINT])`, the autoconf
mirror of the CMake `bl_detect_suite()` function:

1. if `GLOB-HINT` is given (a shell glob of candidate absolute driver paths for an
   OFF-`PATH` vendor install), the first executable match wins — the equivalent of
   CMake's `find_program(... NO_DEFAULT_PATH)` first pass;
2. otherwise / on miss it falls back to `AC_PATH_PROG` (search `$PATH`);
3. on success sets `BL_HAVE_<KEY>=yes`, records `BL_<KEY>_GCC` (full path) and
   `BL_<KEY>_BINDIR` — the driver's directory, **only when found off `PATH`**
   (empty on `PATH`, so the `.mk` default `CROSS` prefix is used unchanged);
4. on failure sets `BL_HAVE_<KEY>=no`; the target is later skipped, not fatal.

`configure` `AC_SUBST`s these into **`config.mk`** (from `config.mk.in`) and emits
a convenience **`Makefile.detected`** (from `Makefile.detected.in`). For the chosen
`TARGET`, `Makefile.detected` reads the target's own `CROSS` prefix out of
`config/targets/<t>.mk` and, if that prefix is a bare tool prefix whose suite was
found off-`PATH`, injects `CROSS=<detected-bindir>/<mk-prefix>` into the real
`make`. Combining the detected bin dir with the target's *own* prefix keeps the
exact triple correct (e.g. an `xtensa-esp32s3-elf-` target still selects the
`-s3` driver in the shared ESP bin dir). On-`PATH` suites (arm, riscv) get no
override, so the `.mk` default is used verbatim.

Suites probed (from `toolchains.md` / the machine inventory in `~/CLAUDE.md`):

| KEY | driver | where | driven by |
|---|---|---|---|
| `arm` | `arm-none-eabi-gcc` | `$PATH` | `make TARGET=` |
| `avr` | `avr-gcc` | `~/avr8-gnu-toolchain-*/*/bin` (modern), else `$PATH` | `make TARGET=` (CROSS override) |
| `riscv` | `riscv64-unknown-elf-gcc` | `$PATH` | `make TARGET=` |
| `avr32` | `avr32-gcc` | `~/avr32/install-*/bin` | `make TARGET=` (CROSS override) |
| `xtensa` | `xtensa-esp32-elf-gcc` | `~/.espressif/tools/xtensa-esp-elf/*/xtensa-esp-elf/bin` | `make TARGET=` (CROSS override) |
| `xc8` | `xc8-cc` | `/opt/microchip/xc8/*/bin` | `scripts/build_xc_*.sh` |
| `xc16` | `xc16-gcc` | `/opt/microchip/xc16/*/bin` | `scripts/build_xc_*.sh` |
| `xc32` | `xc32-gcc` | `/opt/microchip/xc32/*/bin` | `scripts/build_xc_*.sh` |
| `xcdsc` | `xc-dsc-gcc` | `/opt/microchip/xc-dsc/*/bin` | `scripts/build_xc_*.sh` |

> **XC suites** (`xc8/xc16/xc32/xcdsc`) are detected and reported for a complete
> picture, but Microchip compilers have GCC-incompatible CLIs and build via
> `scripts/build_xc_*.sh`, **not** the `make TARGET=` flow (see `toolchains.md`).

## Mapping to the CMake layer

| concept | CMake (`CMakeLists.txt`) | autoconf (this layer) |
|---|---|---|
| detection primitive | `bl_detect_suite(KEY EXE HINTS …)` | `BL_DETECT_SUITE(KEY, EXE, GLOB)` |
| off-`PATH` first pass | `find_program(... NO_DEFAULT_PATH)` | glob-hint loop over `test -x` |
| `PATH` fallback | `find_program(...)` | `AC_PATH_PROG` |
| found flag | `BL_HAVE_<KEY>` | `BL_HAVE_<KEY>` |
| compiler path | `BL_<KEY>_GCC` | `BL_<KEY>_GCC` |
| CROSS override | `BL_<KEY>_CROSS` (empty on `PATH`) | `BL_<KEY>_BINDIR` + target's own `.mk` prefix |
| report | `bl_report` custom target | `configure` summary + `make -f Makefile.detected report` |
| build driver | `add_custom_target` → `make TARGET=` | `Makefile.detected` → `make TARGET=` |
| selection | `-DBL_TARGETS=…` / `-DBL_APP=` | `--with-target=` / `--with-app=` / `TARGET=` on the wrapper |

## Files

Versioned **source inputs** only: `configure.ac`, `config.mk.in`,
`Makefile.detected.in`, `m4/bl_detect.m4`, this doc. The autotools **outputs**
(`configure`, `autom4te.cache/`, `aclocal.m4`, `config.status`, `config.log`,
`config.mk`, `Makefile.detected`) are generated and `.gitignore`d — regenerate
them with `autoreconf -i && ./configure`.

## Verified on this machine (2026-07)

`autoreconf -i` then `./configure` detected all nine suites:

```
ok arm    /usr/bin/arm-none-eabi-gcc
ok avr    ~/avr8-gnu-toolchain-4.0.0.52-linux/.../bin/avr-gcc   (off-PATH, modern)
ok riscv  /usr/bin/riscv64-unknown-elf-gcc
ok avr32  ~/avr32/install-3.4.2/bin/avr32-gcc
ok xtensa ~/.espressif/tools/xtensa-esp-elf/esp-15.2.0_20251204/.../xtensa-esp32-elf-gcc
ok xc8    /opt/microchip/xc8/v2.49/bin/xc8-cc
ok xc16   /opt/microchip/xc16/v2.10/bin/xc16-gcc
ok xc32   /opt/microchip/xc32/v5.10/bin/xc32-gcc
ok xcdsc  /opt/microchip/xc-dsc/v3.19/bin/xc-dsc-gcc
```

Two end-to-end builds through the generated `Makefile.detected`:

| target | suite | how | text |
|---|---|---|---|
| `atsamd21g18a` | arm (PATH) | `make TARGET=atsamd21g18a` | 3604 B |
| `atmega328p` | avr (off-PATH) | `make TARGET=atmega328p CROSS=<modern-avr>/avr-` | 3866 B |

The `atmega328p` build exercises the off-`PATH` `CROSS=` override — the emitted
`objcopy`/`size` commands run from `~/avr8-gnu-toolchain-*` (modern `avr-gcc`),
not the system `avr-gcc` on `PATH`.

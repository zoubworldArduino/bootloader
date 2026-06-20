# Embedded development workflow (Cortex-M)

> How we develop, compile, flash and debug a bootloader.
> Updated as the project evolves.

## 0. PROCESS — development cycle (defined by Pierre)

Driver files (at the project **root**):
`spec.md`, `todo.md`, `unit-test.md`, `test.md`, and at release time
`readme.md`, `revision.md`.

### Cycle on every directive from Pierre

```
directive
  └─► 1. spec.md      : complete the specification from the directive
        └─► 2. todo.md : derive implementation + task list
              └─► 3. IMPLEMENT the code
                    └─► 4. write unit tests   (documented in unit-test.md)
                          + system tests       (documented in test.md)
                          └─► 5. VERIFY COMPILATION on 1 or all targets
                                └─► 6. run unit tests
                                      └─► 7. run global/system tests
                                            └─► 8. RUN ON TARGET if possible,
                                                  in VERBOSE, then ANALYZE the output
                                                  to validate correct behavior
                                                  └─► 9. RE-COMPILE in OPTIMIZED mode
                                                        without verbose / without debug
```

Rules:
- Always start from `spec.md` (source of truth) → `todo.md` (plan) before coding.
- Compilation is a quality gate: if it does not compile on the target(s), do not
  proceed to tests.
- Step 8: **debug + verbose** build to observe real on-target behavior; trace
  analyzed at the end.
- Step 9: **release-like** optimized build (`-Os`, no logs/verbose/debug asserts)
  to confirm it still holds without the debug scaffolding.

### RELEASE cycle (when Pierre asks for a "release")

```
1. Run the FULL cycle above (steps 1→9).
2. Document the code:
     - C    → Doxygen
     - Java → Javadoc
3. Create / complete readme.md:
     - brief + app objectives
     - prerequisites
     - install / programming (flash)
     - features
     - usage
4. Create revision.md: revision items + changelog.
5. Produce DELIVERABLES:
     - embedded → .hex file (+ .bin / .elf as needed)
```

---

## Embedded technical details

## 1. Cross toolchain (cross-compilation)

We do not compile for the host (x86_64 Linux) but for the ARM target.
`arm-none-eabi-*` tools (bare-metal, no full Linux/libc on target):

| Tool | Role |
|---|---|
| `arm-none-eabi-gcc` | Cross C/C++ compiler (13.2.1 installed) |
| `arm-none-eabi-ld` | Linker (via the `.ld` linker script) |
| `arm-none-eabi-objcopy` | ELF → binary/hex conversion (flashable) |
| `arm-none-eabi-size` | Section sizes (.text/.data/.bss) vs available flash/RAM |
| `arm-none-eabi-objdump` | Disassembly / inspection |
| `arm-none-eabi-gdb` | Step debugging (via OpenOCD) — **install if needed** |

Typical bootloader flags: `-mcpu=cortex-m0plus -mthumb -Os -ffunction-sections
-fdata-sections -Wl,--gc-sections --specs=nano.specs --specs=nosys.specs`.

## 2. Build steps

```
.c/.S  --gcc-->  .o  --ld(+linker.ld)-->  .elf  --objcopy-->  .bin / .hex
```

- The **linker script** (`.ld`) places code at the right flash address
  (e.g. SAMD21: bootloader @ `0x0000`, app @ `0x2000`).
- `objcopy -O binary` → raw image to flash; `-O ihex` → Intel HEX.
- Always check `arm-none-eabi-size`: a bootloader must fit its reserved area
  (e.g. 8 KB on SAMD21).

## 3. Flash / upload (to be locked per target)

Possible options:
- **SWD/JTAG** via OpenOCD + probe (CMSIS-DAP, ST-Link, J-Link) — to flash the
  bootloader itself ("who flashes the flasher").
- **bossac** (SAM-BA) — for the app, once the bootloader is in place.
- **UART/USB** — depending on the protocol we implement.

## 4. Debug cycle

- OpenOCD opens a GDB server; `gdb` connects (`target remote :3333`).
- Breakpoints on `Reset_Handler`, check VTOR relocation, jump to app.
- LED/GPIO as "poor man's printf" when no serial available.

## 5. Cortex-M bootloader key concepts (memo)

- **Vector table**: `[0]=initial MSP`, `[1]=Reset_Handler`. At `0x0000` on reset.
- **Jump to app**: read app MSP (`*(app_base)`), read app reset vector
  (`*(app_base+4)`), `__set_MSP()`, set `SCB->VTOR = app_base`, branch.
- **Bootloader entry trigger**: double-tap reset, GPIO button, magic value in
  uninitialized RAM, or absent/invalid app.
- **Flash write**: via the NVM controller (NVMCTRL on SAMD) — erase page then
  write by page/row; self-programmable flash.

## Useful commands (to enrich)

```bash
# Size of an ELF
arm-none-eabi-size build/bootloader.elf

# ELF -> binary
arm-none-eabi-objcopy -O binary build/bootloader.elf build/bootloader.bin

# Disassemble
arm-none-eabi-objdump -d build/bootloader.elf | less
```

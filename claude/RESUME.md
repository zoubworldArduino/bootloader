# RESUME checkpoint (paused per directive #39)

- **Paused at:** 2026-06-20 03:14 CEST. **Resume target:** ~2026-06-20 07:14 CEST (+4h).
  Resume-after epoch: **1781932442**.
- **Active slice (directive #29):** ATSAMD20J18 / USART / arduino-like bootloader.
- **Method reminder:** tree → APIs(.h) → impl(.c); one MCU/one protocol slice; commit on
  compile-OK; author = zoubata <zoubata@yahoo.fr> only (never Claude / never the real
  pro/personal emails — those live ONLY in ~/.claude memory).

## Done so far (this slice)
- Common APIs: `include/{bl_types,hal,transport(+autoprobe),bl_protocol,bl_app}.h`.
- Library APIs: `crc,hexparse,stk500,samba,xmodem` (.h). blhex dir created (no .h yet).
- SAMD20 driver IMPL done: `gclk_U2102.{c,h}`, `port_U2210.{c,h}`, `nvmctrl_U2207.{c,h}`.
- SAMD20 `startup/startup_samd20.c` (vectors, Reset, VTOR, calls `bl_main()`).
- Linkers: `samd20j18_{bootzone,boot2nd,app}.ld` (#32). Vendored `src/samd20/cmsis/` +
  `cmsis/core/`. CREDITS.md, LICENSE (Apache-2.0 © zoubata). git init (zoubata identity).
- Build include flags discovered: `-mcpu=cortex-m0plus -mthumb -Isrc/samd20/cmsis
  -Icmsis/core -Iinclude -D__ATSAMD20J18__`.

## NEXT STEPS (resume here, in order) → reach compile-OK → commit
1. **SERCOM USART driver** `src/samd20/driver/sercom/driver_sercom_U2201.{h,c}`.
   ⚠️ This 2022 DFP uses the **flat register style**. SERCOM union members:
   `USART_INT` (internal clock — use for async UART) and `USART_EXT`. Registers are named
   `SERCOM_CTRLA/CTRLB/BAUD/INTFLAG/STATUS/SYNCBUSY/DATA`; field macros use the
   `SERCOM_USART_INT_*` prefix (e.g. `SERCOM_USART_INT_CTRLA_MODE(1)` = USART w/ internal
   clock, `..._CTRLA_DORD`, `..._CTRLB_RXEN/TXEN`, `..._INTFLAG_RXC/DRE`). **Verify exact
   USART_INT member names in `src/samd20/cmsis/component/sercom.h` before coding.**
   Expose `extern const transport_drv_t sercom_u2201_usart;` (init/getc/putc/data_ready).
   SERCOM3 + pin mux as the arduino default (confirm pins later via config).
2. Core glue: `src/core/transport.c` (select/active/wrappers/autoprobe),
   `src/core/bl_protocol.c` (image mgr on hal_flash), `src/library/crc/crc.c`.
3. `src/samd20/hal_samd20.c` — implement hal.h (clock_init→gclk, flash_*→nvmctrl,
   led/trigger→port, jump_to_app: set MSP+VTOR+branch, memmap{flash 256K, app_base 0x2000,
   page 64, erase 256, bl 0x2000}).
4. `src/library/samba/samba.c` — arduino-like SAM-BA monitor subset (V/N/W/w/R/G).
5. `src/app/arduino/arduino_app.c` — `bl_main()`: hal init, trigger check, select USART
   transport, run samba; jump to app.
6. `config/targets/atsamd20j18.{h,mk}` + top-level **`Makefile`** (TARGET=atsamd20j18,
   bootzone profile; debug+verbose and release profiles).
7. **Compile** (`make TARGET=atsamd20j18`), fix errors, `arm-none-eabi-size`, record in
   size-budget.md. → **git commit** "samd20 usart arduino-like: first compile-OK".
8. Then test artifacts (#36): build BL in app area (boot2nd) + `test/app_uart/` basic app.

## Open questions (ask.md): all Q1–Q9 answered. None blocking.

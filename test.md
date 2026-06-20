# System / global tests

> End-to-end tests of the bootloader on a real or emulated target: build → flash
> bootloader → send a firmware image over the link → verify → jump to app.
> Status: not yet implemented.

## Strategy

- Per target: build the bootloader, program it (SWD/OpenOCD or ISP for AVR).
- Drive the wire protocol from a host script to upload a small known app.
- Validate: erase, write, verify (CRC), jump; observe app running.
- Where no hardware: emulate (QEMU for some Cortex-M, simavr for AVR) if feasible.
- Step 8 of the workflow: run a **verbose** build and analyze the trace.

## On-target test setup (directive #36)

- Build the **bootloader in the application area** (2nd-stage placement, linkers
  `samd20j18_boot2nd.ld` / `samd20j18_app.ld` from #32) so it loads onto a board that
  already keeps its **factory bootloader** — no SWD needed to try it.
- Build a **basic UART test app** (`test/app_uart/`): on boot it sets up the same SERCOM
  USART, prints a banner and echoes bytes (+ blinks the LED). It is the payload the
  bootloader programs, proving the full **receive → flash → verify → jump → run** chain.
- **Targets:** real **Arduino** boards (SAMD/AVR). Pierre **connects the hardware later**;
  artifacts (`.hex`/`.bin`) are kept ready in `build/` for that moment.
- Host side: `avrdude`/`bossac` (extern/host-tools) and our `host/` uploader.

## Built artifacts (ATSAMD20J18) — ready for HW

| Artifact | Build | Placement | Size |
|---|---|---|---|
| `build/atsamd20j18/bootloader.hex` | `make TARGET=atsamd20j18` | boot zone @ 0x0000 | text 3032 B |
| `build/atsamd20j18/app_uart.hex` | `make TARGET=atsamd20j18 testapp` | app @ 0x2000 (VTOR set) | text 1984 B |

Procedure when HW is connected (Pierre): flash `bootloader.hex` (SWD/openocd), open the
SERCOM3 USART @115200; the BL stays (no valid app) and speaks SAM-BA; upload `app_uart`,
verify, jump; the app prints "APP UART OK" and echoes — confirming receive→flash→jump→run.

## Planned scenarios

| ID | Target | Scenario | Expected |
|---|---|---|---|
| S1 | SAMD21 | enter bootloader via trigger | stays in BL, responds to identify |
| S2 | SAMD21 | upload + verify dummy app | CRC ok, app runs after jump |
| S3 | SAMD21 | no trigger, valid app present | jumps directly to app |
| S4 | SAMD21 | corrupted upload (bad CRC) | rejected, no jump |
| S5 | (later) | per additional target | same matrix |

## Trace analysis checklist (verbose run)

- [ ] Clock initialized to expected frequency
- [ ] Comm link up at expected baud
- [ ] Each command acknowledged correctly
- [ ] Flash erase/write addresses within app region
- [ ] Verify CRC matches
- [ ] Clean jump (correct MSP/VTOR), app banner observed

## Results

_(none yet)_

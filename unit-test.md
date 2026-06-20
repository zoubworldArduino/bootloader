# Unit tests

> Unit tests of the arch-agnostic **common core**, compiled on the **host** with a
> mock HAL (in-memory flash, loopback comm). No hardware required.
> Status: not yet implemented (core not written).

## Strategy

- Build `src/core/*.c` natively with host `gcc` + a mock HAL (`test/mock_hal.c`).
- Mock flash = RAM array; mock comm = byte FIFO loopback.
- Lightweight assertions (custom macros or a tiny framework).

## Planned cases

| ID | Module | Case | Expected |
|---|---|---|---|
| U1 | CRC | known vectors | matches reference CRC |
| U2 | protocol | well-formed frame | parsed, correct command dispatched |
| U3 | protocol | bad CRC frame | rejected, NAK |
| U4 | protocol | truncated/oversized frame | rejected, no overflow |
| U5 | image mgr | write page within range | mock flash updated correctly |
| U6 | image mgr | write out of app range | rejected |
| U7 | image mgr | verify CRC over range | matches written data |
| U8 | entry | trigger true/false | returns stay/jump correctly |

## Implemented

- Harness: `test/host/{mock_hal.c,test_protocol.c}`, run via `make test` (host gcc).
- Mock HAL: RAM-backed flash (64 KB), recorded jump, no hardware.

## Results — 2026-06-20

`make test` → **ALL TESTS PASSED: 14 checks, 0 failures**

| Case | What | Result |
|---|---|---|
| U1 | CRC-16/CCITT & CRC-32/IEEE known vectors ("123456789") | ✅ 0x29B1 / 0xCBF43926 |
| U5 | image manager write → flash content matches | ✅ |
| U7 | image verify CRC-32 (match) | ✅ |
| — | image verify bad CRC → BL_ERR_VERIFY | ✅ |
| U6 | write below app_base → BL_ERR_RANGE | ✅ |
| U2 | SAM-BA `V#` replies banner | ✅ |
| — | SAM-BA `W,..#` reaches flash; `G,..#` flushes + jumps | ✅ |

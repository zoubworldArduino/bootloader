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

## Results

_(none yet)_

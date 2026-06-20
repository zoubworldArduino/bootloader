# host/python — blhex uploader (Python)

One of the three host uploader implementations (C / Java / **Python**, directive #51).
Speaks our `blhex` protocol (Intel-HEX + extension records; see `spec.md` §4.5).

## Requirements
- Python 3.8+
- `pyserial` (only for actually sending: `pip install pyserial`). `--dry-run` and
  `--selftest` work without it.

## Usage
```bash
# No hardware: verify framing + CRC against the firmware's rules
python3 blhex_upload.py --selftest

# Show the blhex lines that would be sent
python3 blhex_upload.py --dry-run app.bin --addr 0x2000 --go

# Real upload over serial to a board running the blhex bootloader (APP=blhex)
python3 blhex_upload.py --port /dev/ttyACM0 app.bin --addr 0x2000 --erase --verify --go
```

## Verified
`make test-interop` pipes this uploader's output into the C firmware `blhex` engine
(mock HAL) and checks the programmed flash + jump match — host↔firmware interop. ✅

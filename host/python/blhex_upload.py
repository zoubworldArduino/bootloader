#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
"""blhex uploader (host side) — speaks our Intel-HEX + extension-record protocol.

Frame format matches src/library/blhex + src/library/hexparse:
  :LL AAAA TT [DD..] CC      (Intel-HEX; CC = two's-complement checksum)
Extension record types (user range):
  0xA0 IDENTIFY  0xA1 ERASE(addr,len)  0xA2 IMAGE_CRC(crc32)  0xA3 GO(addr)

Usage:
  blhex_upload.py --selftest                 # no hardware: verify framing + CRC
  blhex_upload.py --dry-run app.bin --addr 0x2000
  blhex_upload.py --port /dev/ttyACM0 app.bin --addr 0x2000 --erase --verify --go
"""
import argparse, sys, zlib


def ihex_line(rec_type: int, addr16: int = 0, data: bytes = b"") -> str:
    """Build one Intel-HEX line (with checksum), matching hexparse.c."""
    body = bytes([len(data), (addr16 >> 8) & 0xFF, addr16 & 0xFF, rec_type]) + data
    chk = (-sum(body)) & 0xFF
    return ":" + body.hex().upper() + f"{chk:02X}"


def records_for_image(data: bytes, base: int, chunk: int = 16):
    """Yield blhex lines to program `data` at flash address `base`."""
    yield ihex_line(0xA0)                                  # IDENTIFY
    yield ihex_line(0xA1, 0, base.to_bytes(4, "big") + len(data).to_bytes(4, "big"))  # ERASE
    off = 0
    cur_upper = None
    while off < len(data):
        addr = base + off
        upper = (addr >> 16) & 0xFFFF
        if upper != cur_upper:                            # ext-linear-address
            yield ihex_line(0x04, 0, upper.to_bytes(2, "big"))
            cur_upper = upper
        n = min(chunk, len(data) - off)
        yield ihex_line(0x00, addr & 0xFFFF, data[off:off + n])
        off += n
    crc = zlib.crc32(data) & 0xFFFFFFFF
    yield ihex_line(0xA2, 0, crc.to_bytes(4, "big"))      # IMAGE_CRC


def selftest() -> int:
    # CRC-32 must match our crc32_ieee ("123456789" -> 0xCBF43926).
    assert zlib.crc32(b"123456789") & 0xFFFFFFFF == 0xCBF43926
    # Known Intel-HEX checksum: ":00000001FF" is the canonical EOF.
    assert ihex_line(0x01) == ":00000001FF"
    # Round-trip: checksum makes the byte sum land on 0 (parser's rule).
    line = ihex_line(0x00, 0x2000, bytes(range(16)))
    body = bytes.fromhex(line[1:])
    assert sum(body) & 0xFF == 0
    print("python selftest: OK (crc32, ihex checksum, EOF)")
    return 0


def main() -> int:
    ap = argparse.ArgumentParser(description="blhex uploader")
    ap.add_argument("image", nargs="?", help="raw .bin to program")
    ap.add_argument("--addr", type=lambda x: int(x, 0), default=0x2000)
    ap.add_argument("--port"); ap.add_argument("--baud", type=int, default=115200)
    ap.add_argument("--erase", action="store_true"); ap.add_argument("--verify", action="store_true")
    ap.add_argument("--go", action="store_true")
    ap.add_argument("--dry-run", action="store_true"); ap.add_argument("--selftest", action="store_true")
    a = ap.parse_args()

    if a.selftest:
        return selftest()
    if not a.image:
        ap.error("image required (or use --selftest)")

    data = open(a.image, "rb").read()
    lines = list(records_for_image(data, a.addr))
    lines.append(ihex_line(0x01))                          # EOF (triggers verify)
    if a.go:
        lines.append(ihex_line(0xA3, 0, a.addr.to_bytes(4, "big")))

    if a.dry_run or not a.port:
        print("\n".join(lines))
        if not a.port:
            print("# (no --port: dry run)", file=sys.stderr)
        return 0

    import serial                                          # lazy: only when sending
    ser = serial.Serial(a.port, a.baud, timeout=2)
    for ln in lines:
        ser.write((ln + "\n").encode())
        resp = ser.readline().decode(errors="replace").strip()
        print(f"{ln[:20]:<20} -> {resp}")
        if resp.startswith("!"):
            print("NAK from device", file=sys.stderr); return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())

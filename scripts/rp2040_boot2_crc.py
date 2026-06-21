#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
"""Compute / insert the RP2040 boot2 CRC32 checksum.

The RP2040 bootrom copies the first 256 bytes of external QSPI flash into SRAM
and only runs them if the LAST 4 bytes are a valid CRC32 over the preceding 252
bytes. The CRC is the "CRC-32/MPEG-2" variant:

    polynomial 0x04C11DB7, init 0xFFFFFFFF, NO input reflection,
    NO output reflection, NO final XOR.

This is the exact algorithm the bootrom checks (datasheet 2.8.1.3) and the same
one the Pico SDK's `pad_checksum` tool uses. The checksum word is stored
LITTLE-ENDIAN at offset 252 of the 256-byte block.

Usage:
    # Patch a raw .bin in place (boot2 = first 256 bytes of the image):
    rp2040_boot2_crc.py build/rp2040/bootloader_blhex.bin

    # Verify only (non-zero exit if the stored CRC is wrong):
    rp2040_boot2_crc.py --check build/rp2040/bootloader_blhex.bin

    # Read from one file, write the patched 256-byte block to another:
    rp2040_boot2_crc.py in.bin -o boot2_patched.bin
"""
import argparse
import sys

BOOT2_SIZE = 256
CRC_SPAN = 252  # CRC covers bytes [0 .. 251]


def crc32_mpeg2(data: bytes) -> int:
    """CRC-32/MPEG-2: poly 0x04C11DB7, init 0xFFFFFFFF, no reflect, no xorout."""
    crc = 0xFFFFFFFF
    for byte in data:
        crc ^= byte << 24
        for _ in range(8):
            if crc & 0x80000000:
                crc = ((crc << 1) ^ 0x04C11DB7) & 0xFFFFFFFF
            else:
                crc = (crc << 1) & 0xFFFFFFFF
    return crc & 0xFFFFFFFF


def main() -> int:
    ap = argparse.ArgumentParser(description="RP2040 boot2 CRC32 (MPEG-2) tool")
    ap.add_argument("binary", help="input image; boot2 is its first 256 bytes")
    ap.add_argument("-o", "--output",
                    help="write the patched 256-byte boot2 block here "
                         "(default: patch the input image in place)")
    ap.add_argument("--check", action="store_true",
                    help="only verify the stored CRC; exit 1 if it is wrong")
    args = ap.parse_args()

    with open(args.binary, "rb") as f:
        image = bytearray(f.read())

    if len(image) < BOOT2_SIZE:
        sys.stderr.write(
            f"error: image is {len(image)} bytes, need at least {BOOT2_SIZE}\n")
        return 2

    block = image[:BOOT2_SIZE]
    crc = crc32_mpeg2(bytes(block[:CRC_SPAN]))

    if args.check:
        stored = int.from_bytes(block[CRC_SPAN:BOOT2_SIZE], "little")
        if stored == crc:
            print(f"OK: boot2 CRC32 = 0x{crc:08X} (valid)")
            return 0
        sys.stderr.write(
            f"FAIL: stored CRC 0x{stored:08X} != computed 0x{crc:08X}\n")
        return 1

    block[CRC_SPAN:BOOT2_SIZE] = crc.to_bytes(4, "little")

    if args.output:
        with open(args.output, "wb") as f:
            f.write(block)
        print(f"wrote 256-byte boot2 block with CRC32 0x{crc:08X} to "
              f"{args.output}")
    else:
        image[:BOOT2_SIZE] = block
        with open(args.binary, "wb") as f:
            f.write(image)
        print(f"patched {args.binary}: boot2 CRC32 = 0x{crc:08X} "
              f"at offset {CRC_SPAN}")
    return 0


if __name__ == "__main__":
    sys.exit(main())

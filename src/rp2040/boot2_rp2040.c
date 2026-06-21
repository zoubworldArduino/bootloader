/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file boot2_rp2040.c
 * \brief RP2040 stage-2 bootloader (boot2) PLACEHOLDER / reserved block.
 *
 * HONEST STATUS: this is a RESERVED 256-byte block, NOT a working boot2. On the
 * RP2040 the bootrom copies the first 256 bytes of external QSPI flash into SRAM,
 * checks that the LAST 4 bytes are a CRC32 (poly 0x04c11db7, init 0xffffffff, no
 * reflect, no xor-out) over the preceding 252 bytes, and if valid runs them. A
 * real boot2 configures the SSI/XIP for the specific QSPI part (e.g. W25Q080) and
 * then jumps to flash_base + 0x100. Implementing that correctly is part-specific
 * and is a HW-validation TODO.
 *
 * What this file does:
 *  - reserves exactly 256 bytes in the .boot2 section (linker places it at the
 *    flash origin 0x10000000) so the image layout (boot2 | vectors@+0x100 | code)
 *    is correct and the bootloader links/sizes as it will on real hardware;
 *  - leaves the last 4 bytes as a CRC slot (zeroed); the CRC32 is computed and
 *    inserted post-link by scripts/rp2040_boot2_crc.py (CRC-32/MPEG-2: poly
 *    0x04C11DB7, init 0xFFFFFFFF, no reflect, no xor-out, over bytes [0..251],
 *    stored little-endian at offset 252). That makes the CRC slot REAL; the boot2
 *    *body* below is still a placeholder (no SSI/XIP setup), so a CRC-valid block
 *    alone does not yet boot a real QSPI part — that needs a vendor boot2 body.
 *
 * To make a bootable image: replace this block with a vendor boot2 (the Pico SDK
 * ships per-flash variants such as boot2_w25q080.S), run scripts/rp2040_boot2_crc.py
 * on the resulting .bin to append the CRC32, OR rely on the bootrom's USB MSC
 * (BOOTSEL/UF2) path to flash a properly-checksummed UF2.
 */
#include <stdint.h>

/* 256-byte reserved boot2 block: 63 words of 0x00 + a zeroed CRC32 slot. The
 * linker KEEPs this in .boot2 at the flash origin. NOT a runnable boot2. */
__attribute__((section(".boot2"), used, aligned(4)))
const uint32_t boot2_reserved[64] = {
    /* [0..62] stage-2 code would go here (currently empty / placeholder) */
    /* [63] CRC32 checksum slot, filled by the image-finalisation tool    */
    0
};

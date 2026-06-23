/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file test_uf2.c
 * \brief Host tests for the UF2 block parser + programming via the image manager.
 */
#include "uf2.h"
#include "hal.h"
#include <stdio.h>
#include <string.h>

extern uint8_t mock_flash[];
static int g_tests, g_fails;
#define CHECK(c) do { g_tests++; if(!(c)){g_fails++; printf("  FAIL %s:%d %s\n",__FILE__,__LINE__,#c);} } while(0)

static void wr32(uint8_t *p, uint32_t v){ p[0]=v; p[1]=v>>8; p[2]=v>>16; p[3]=v>>24; }

/* Build a UF2 block: target addr, payload (size bytes), block_no/num_blocks. */
static void make_block(uint8_t *s, uint32_t addr, const uint8_t *pl, uint32_t size,
                       uint32_t no, uint32_t total, uint32_t flags)
{
    memset(s, 0, UF2_BLOCK_SIZE);
    wr32(s+0, UF2_MAGIC_START0); wr32(s+4, UF2_MAGIC_START1);
    wr32(s+8, flags); wr32(s+12, addr); wr32(s+16, size);
    wr32(s+20, no); wr32(s+24, total); wr32(s+28, 0);
    if (pl) memcpy(s+32, pl, size);
    wr32(s+UF2_BLOCK_SIZE-4, UF2_MAGIC_END);
}

int main(void)
{
    uint8_t sec[UF2_BLOCK_SIZE];
    uf2_block_t b;
    uint8_t page[64];
    bl_image_t img;
    bl_addr_t base = hal_memmap()->app_base;

    /* U1: a malformed sector (bad magic) is rejected. */
    memset(sec, 0, sizeof sec);
    CHECK(!uf2_parse(sec, &b));

    /* U2: a valid block parses its fields. */
    uint8_t pl0[256], pl1[256];
    for (int i = 0; i < 256; i++) { pl0[i] = (uint8_t)(i+1); pl1[i] = (uint8_t)(0x55 ^ i); }
    make_block(sec, base, pl0, 256, 0, 2, 0);
    CHECK(uf2_parse(sec, &b));
    CHECK(b.target_addr == base && b.payload_size == 256 && b.num_blocks == 2);
    CHECK(b.data[0] == 1 && b.data[255] == 0);

    /* U3: programming two blocks lands the payloads in flash and completes. */
    bl_app_erase(hal_memmap());
    bl_image_begin(&img, page);
    uf2_init(&img);
    make_block(sec, base, pl0, 256, 0, 2, 0);
    CHECK(uf2_parse(sec, &b) && uf2_program(&b) == BL_OK);
    CHECK(!uf2_complete());
    make_block(sec, base + 256, pl1, 256, 1, 2, 0);
    CHECK(uf2_parse(sec, &b) && uf2_program(&b) == BL_OK);
    CHECK(uf2_complete());
    CHECK(memcmp(&mock_flash[base], pl0, 256) == 0);
    CHECK(memcmp(&mock_flash[base + 256], pl1, 256) == 0);

    /* U4: a NOFLASH (metadata) block counts but writes nothing. */
    bl_app_erase(hal_memmap());
    bl_image_begin(&img, page);
    uf2_init(&img);
    make_block(sec, 0xDEAD0000u, pl0, 256, 0, 1, UF2_FLAG_NOFLASH);
    CHECK(uf2_parse(sec, &b) && uf2_program(&b) == BL_OK);
    CHECK(uf2_complete());

    if (g_fails == 0) printf("ALL TESTS PASSED: %d checks, 0 failures\n", g_tests);
    else { printf("FAILED: %d/%d\n", g_fails, g_tests); return 1; }
    return 0;
}

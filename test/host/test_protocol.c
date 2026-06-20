/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file test_protocol.c
 * \brief Host unit tests for the arch-agnostic protocol layer: CRC, image
 *        manager, and the SAM-BA parser — against the mock HAL. No hardware.
 */
#include "crc.h"
#include "bl_protocol.h"
#include "samba.h"
#include "hal.h"
#include <stdio.h>
#include <string.h>

extern uint8_t  mock_flash[];
extern uint32_t mock_jump_addr;

static int g_tests, g_fails;
#define CHECK(cond) do { g_tests++; if (!(cond)) { \
    g_fails++; printf("  FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); } } while (0)

/* ---- SAM-BA emit capture ------------------------------------------------- */
static char capbuf[256]; static int capn;
static bl_status_t cap_emit(uint8_t c) { if (capn < 255) capbuf[capn++] = (char)c; return BL_OK; }
static void feed_str(samba_t *s, const char *p) { while (*p) samba_feed(s, (uint8_t)*p++); }

int main(void)
{
    /* U1: CRC known vectors over "123456789". */
    const uint8_t v[] = "123456789";
    CHECK(crc16_ccitt(v, 9) == 0x29B1);
    CHECK(crc32_ieee(v, 9) == 0xCBF43926u);

    /* U5/U7: image manager write + CRC verify. */
    uint8_t page[64];
    bl_image_t img;
    uint8_t data[100];
    for (int i = 0; i < 100; i++) data[i] = (uint8_t)(i * 7 + 1);

    CHECK(bl_app_erase(hal_memmap()) == BL_OK);
    CHECK(bl_image_begin(&img, page) == BL_OK);
    CHECK(bl_image_seek(&img, 0x2000) == BL_OK);
    CHECK(bl_image_write(&img, data, sizeof data) == BL_OK);
    CHECK(bl_image_end(&img) == BL_OK);
    CHECK(memcmp(&mock_flash[0x2000], data, sizeof data) == 0);   /* really written */
    CHECK(bl_image_verify(&img, crc32_ieee(data, sizeof data)) == BL_OK);
    CHECK(bl_image_verify(&img, 0xDEADBEEFu) == BL_ERR_VERIFY);   /* bad CRC rejected */

    /* U6: out-of-range write rejected. */
    bl_image_t img2; uint8_t page2[64];
    bl_image_begin(&img2, page2);
    CHECK(bl_image_seek(&img2, 0x10) == BL_ERR_RANGE);            /* below app_base */

    /* U2: SAM-BA identify (V) replies, and a word write reaches flash. */
    samba_t mon; bl_image_t mimg; uint8_t mpage[64];
    bl_image_begin(&mimg, mpage);
    samba_init(&mon, cap_emit, &mimg);
    capn = 0;
    feed_str(&mon, "V#");
    capbuf[capn] = 0;
    CHECK(strstr(capbuf, "BL-samba") != NULL);

    feed_str(&mon, "W,2100,DEADBEEF#");
    mock_jump_addr = 0;
    feed_str(&mon, "G,2000#");                                    /* flushes + jumps */
    CHECK(mock_jump_addr == 0x2000);
    CHECK(mock_flash[0x2100] == 0xEF && mock_flash[0x2103] == 0xDE);

    printf("%s: %d checks, %d failures\n",
           g_fails ? "TESTS FAILED" : "ALL TESTS PASSED", g_tests, g_fails);
    return g_fails ? 1 : 0;
}

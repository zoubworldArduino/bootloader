/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file test_blhex.c
 * \brief Host unit tests for the blhex protocol (Intel-HEX + ext records) against
 *        the mock HAL. No hardware.
 */
#include "blhex.h"
#include "crc.h"
#include "hal.h"
#include <stdio.h>
#include <string.h>

extern uint8_t  mock_flash[];
extern uint32_t mock_jump_addr;

static int g_tests, g_fails;
#define CHECK(c) do { g_tests++; if (!(c)) { g_fails++; \
    printf("  FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); } } while (0)

static char capbuf[256]; static int capn;
static bl_status_t cap_emit(uint8_t c) { if (capn < 255) capbuf[capn++] = (char)c; return BL_OK; }

/* Build and feed one Intel-HEX line (with checksum + newline). */
static void feedline(blhex_t *b, uint8_t type, uint16_t addr,
                     const uint8_t *data, uint8_t len)
{
    char buf[256]; int n = 0;
    uint8_t sum = (uint8_t)(len + (addr >> 8) + (addr & 0xFF) + type);
    n += sprintf(buf + n, ":%02X%04X%02X", len, addr, type);
    for (uint8_t i = 0; i < len; i++) { n += sprintf(buf + n, "%02X", data[i]); sum += data[i]; }
    n += sprintf(buf + n, "%02X\n", (uint8_t)(-(int)sum));
    for (char *p = buf; *p; p++) blhex_feed(b, (uint8_t)*p);
}

int main(void)
{
    blhex_t bx; bl_image_t img; uint8_t page[64];
    bl_image_begin(&img, page);
    blhex_init(&bx, cap_emit, &img);

    /* IDENTIFY → device replies an info line. */
    capn = 0;
    feedline(&bx, 0xA0, 0x0000, NULL, 0);
    capbuf[capn] = 0;
    CHECK(strstr(capbuf, "BLHEX flash=00010000") != NULL);   /* mock flash 64 KB */
    CHECK(strstr(capbuf, "app=00002000") != NULL);

    /* ERASE app region [0x2000, +0x100). */
    uint8_t er[8] = { 0,0,0x20,0x00, 0,0,0x01,0x00 };
    feedline(&bx, 0xA1, 0x0000, er, 8);
    CHECK(mock_flash[0x2000] == 0xFF);

    /* DATA at 0x2000, then IMAGE_CRC, then EOF → verify must pass.
     * (data is page-buffered and only flushed to flash at EOF/bl_image_end). */
    uint8_t data[16];
    for (int i = 0; i < 16; i++) data[i] = (uint8_t)(i * 3 + 5);
    feedline(&bx, 0x00, 0x2000, data, 16);

    uint32_t crc = crc32_ieee(data, 16);
    uint8_t cb[4] = { (uint8_t)(crc>>24), (uint8_t)(crc>>16), (uint8_t)(crc>>8), (uint8_t)crc };
    feedline(&bx, 0xA2, 0x0000, cb, 4);          /* IMAGE_CRC */
    capn = 0;
    feedline(&bx, 0x01, 0x0000, NULL, 0);        /* EOF → flush + verify */
    capbuf[capn] = 0;
    CHECK(capbuf[0] == '.');                      /* ACK = verify OK */
    CHECK(memcmp(&mock_flash[0x2000], data, 16) == 0);   /* now flushed to flash */

    /* Bad CRC → NAK. */
    blhex_t bx2; bl_image_t img2; uint8_t page2[64];
    bl_image_begin(&img2, page2);
    blhex_init(&bx2, cap_emit, &img2);
    feedline(&bx2, 0x00, 0x2000, data, 16);
    uint8_t bad[4] = { 0xDE,0xAD,0xBE,0xEF };
    feedline(&bx2, 0xA2, 0x0000, bad, 4);
    capn = 0;
    feedline(&bx2, 0x01, 0x0000, NULL, 0);
    capbuf[capn] = 0;
    CHECK(capbuf[0] == '!');                      /* NAK = verify fail */

    /* GO 0x2000 → recorded jump. */
    mock_jump_addr = 0;
    uint8_t go[4] = { 0,0,0x20,0x00 };
    feedline(&bx, 0xA3, 0x0000, go, 4);
    CHECK(mock_jump_addr == 0x2000);

    printf("%s: %d checks, %d failures\n",
           g_fails ? "TESTS FAILED" : "ALL TESTS PASSED", g_tests, g_fails);
    return g_fails ? 1 : 0;
}

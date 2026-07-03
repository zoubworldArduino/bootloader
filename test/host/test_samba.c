/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file test_samba.c
 * \brief Host unit tests for the SAM-BA monitor, focused on the binary bulk S/R
 *        transfers, against the mock HAL. No hardware.
 *
 * The 'S' (send file) path streams raw bytes through the image manager to mock
 * flash; 'G' flushes + records the jump — this is the real-upload path and is what
 * we exercise here. The 'R' (receive file) path emits raw bytes straight from a
 * memory-mapped address; since bl_addr_t is a 32-bit MCU address it cannot name a
 * 64-bit host buffer, so R is validated on target, not in this host test.
 */
#include "samba.h"
#include "hal.h"
#include <stdio.h>
#include <string.h>

extern uint8_t  mock_flash[];
extern uint32_t mock_jump_addr;

static int g_tests, g_fails;
#define CHECK(c) do { g_tests++; if (!(c)) { g_fails++; \
    printf("  FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); } } while (0)

static uint8_t capbuf[256]; static int capn;
static bl_status_t cap_emit(uint8_t c) { if (capn < 256) capbuf[capn++] = c; return BL_OK; }

static void feed_str(samba_t *s, const char *p) { while (*p) samba_feed(s, (uint8_t)*p++); }

int main(void)
{
    const bl_addr_t app = hal_memmap()->app_base;   /* mock: 0x2000 */

    /* --- 'S' bulk write: S<app>,<16># then 16 raw bytes, then 'G' to flush. --- */
    samba_t s; bl_image_t img; uint8_t page[64];
    bl_image_begin(&img, page);
    samba_init(&s, cap_emit, &img);

    uint8_t data[16];
    for (int i = 0; i < 16; i++) data[i] = (uint8_t)(i * 7 + 1);

    char cmd[32];
    sprintf(cmd, "N#S%X,%X#", (unsigned)app, 16u);
    feed_str(&s, cmd);                              /* command framing         */
    for (int i = 0; i < 16; i++) samba_feed(&s, data[i]);   /* raw payload     */

    /* Payload is page-buffered; not yet in flash. */
    CHECK(s.xfer == 0);                             /* all 16 bytes consumed   */

    mock_jump_addr = 0;
    sprintf(cmd, "G%X#", (unsigned)app);
    feed_str(&s, cmd);                              /* flush + jump            */
    CHECK(mock_jump_addr == app);
    CHECK(memcmp(&mock_flash[app], data, 16) == 0); /* landed in flash         */

    /* --- second S at an offset: streaming keeps the cursor across pages. --- */
    samba_t s2; bl_image_t img2; uint8_t page2[64];
    bl_image_begin(&img2, page2);
    samba_init(&s2, cap_emit, &img2);
    uint8_t big[80];
    for (int i = 0; i < 80; i++) big[i] = (uint8_t)(255 - i);
    sprintf(cmd, "S%X,%X#", (unsigned)app, 80u);
    feed_str(&s2, cmd);
    for (int i = 0; i < 80; i++) samba_feed(&s2, big[i]);
    sprintf(cmd, "G%X#", (unsigned)app);
    feed_str(&s2, cmd);
    CHECK(memcmp(&mock_flash[app], big, 80) == 0);  /* crosses a 64 B page     */

    /* --- 'V' still works (regression). --- */
    samba_t s3; bl_image_t img3; uint8_t page3[64];
    bl_image_begin(&img3, page3);
    samba_init(&s3, cap_emit, &img3);
    capn = 0;
    feed_str(&s3, "V#");
    capbuf[capn] = 0;
    CHECK(strstr((char *)capbuf, "samba") != NULL);

    printf("%s: %d checks, %d failures\n",
           g_fails ? "TESTS FAILED" : "ALL TESTS PASSED", g_tests, g_fails);
    return g_fails ? 1 : 0;
}

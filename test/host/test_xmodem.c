/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file test_xmodem.c
 * \brief Host unit tests for the XMODEM receive engine against the mock HAL. No
 *        hardware. Covers the CRC handshake, a valid SOH block landing in flash,
 *        a bad-CRC NAK, and the EOT termination.
 */
#include "xmodem.h"
#include "crc.h"
#include "hal.h"
#include <stdio.h>
#include <string.h>

extern uint8_t mock_flash[];

static int g_tests, g_fails;
#define CHECK(c) do { g_tests++; if (!(c)) { g_fails++; \
    printf("  FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); } } while (0)

static uint8_t capbuf[256]; static int capn;
static bl_status_t cap_emit(uint8_t c) { if (capn < 256) capbuf[capn++] = c; return BL_OK; }

/* Feed an SOH (128-byte) frame: seq, ~seq, 128 data bytes, then CRC16 (hi, lo).
 * \p corrupt_crc flips the CRC so the engine must NAK. */
static void feed_soh(xmodem_t *x, uint8_t seq, const uint8_t *data128, int corrupt_crc)
{
    xmodem_feed(x, XM_SOH);
    xmodem_feed(x, seq);
    xmodem_feed(x, (uint8_t)~seq);
    for (int i = 0; i < 128; i++) xmodem_feed(x, data128[i]);
    uint16_t crc = crc16_ccitt(data128, 128);
    if (corrupt_crc) crc ^= 0xFFFF;
    xmodem_feed(x, (uint8_t)(crc >> 8));
    xmodem_feed(x, (uint8_t)crc);
}

int main(void)
{
    xmodem_t xm; bl_image_t img; uint8_t page[64];
    bl_image_begin(&img, page);
    xmodem_init(&xm, XMODEM, cap_emit, &img);

    /* Handshake: xmodem_start sends 'C' to request CRC mode. */
    capn = 0;
    xmodem_start(&xm);
    CHECK(capn == 1 && capbuf[0] == XM_C);

    /* Build a 128-byte block of recognisable data. */
    uint8_t data[128];
    for (int i = 0; i < 128; i++) data[i] = (uint8_t)(i * 7 + 3);

    /* Valid block #1 (CRC good) → ACK and payload lands at app_base (0x2000). */
    capn = 0;
    feed_soh(&xm, 1, data, 0);
    CHECK(capn == 1 && capbuf[0] == XM_ACK);
    CHECK(memcmp(&mock_flash[0x2000], data, 128) == 0);

    /* Bad CRC on block #2 → NAK, block counter does not advance. */
    capn = 0;
    feed_soh(&xm, 2, data, 1);
    CHECK(capn == 1 && capbuf[0] == XM_NAK);

    /* Retransmit of block #2 with a good CRC → ACK and lands right after block #1. */
    capn = 0;
    feed_soh(&xm, 2, data, 0);
    CHECK(capn == 1 && capbuf[0] == XM_ACK);
    CHECK(memcmp(&mock_flash[0x2080], data, 128) == 0);

    /* EOT → engine ACKs and reports BL_OK (end of transfer). */
    capn = 0;
    bl_status_t st = xmodem_feed(&xm, XM_EOT);
    CHECK(st == BL_OK);
    CHECK(capn == 1 && capbuf[0] == XM_ACK);

    printf("%s: %d checks, %d failures\n",
           g_fails ? "TESTS FAILED" : "ALL TESTS PASSED", g_tests, g_fails);
    return g_fails ? 1 : 0;
}

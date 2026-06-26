/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file test_uds.c
 * \brief Host unit tests for the UDS (ISO 14229) flash server over ISO-TP, against
 *        the mock HAL. Exercises ISO-TP multi-frame reassembly of a request, the
 *        download flow (DiagnosticSessionControl, SecurityAccess, RequestDownload,
 *        TransferData landing in mock_flash, RequestTransferExit), ECUReset →
 *        complete, and a negative response (service not supported, wrong block
 *        sequence). No hardware.
 */
#include "isotp.h"
#include "uds.h"
#include "hal.h"
#include <stdio.h>
#include <string.h>

extern uint8_t mock_flash[];

static int g_tests, g_fails;
#define CHECK(c) do { g_tests++; if (!(c)) { g_fails++; \
    printf("  FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); } } while (0)

#define SRV_RX    0x7E0u           /* server receives requests here */
#define SRV_TX    0x7E8u           /* server sends responses here   */
#define APP_BASE  0x2000u

/* Two ISO-TP endpoints with swapped ids model a tester talking to the server. */
static isotp_t  s_tester, s_server;
static uint8_t  s_tbuf[512], s_sbuf[512];
static int      g_fc_seen;         /* Flow Control frames the server emitted */

/* Send a request PDU from tester to server over ISO-TP; return reassembled PDU. */
static uint16_t send_to_server(const uint8_t *req, uint16_t len, const uint8_t **out)
{
    isotp_tx_begin(&s_tester, req, len);
    for (;;) {
        isotp_frame_t f, fc;
        isotp_tx_t ts = isotp_tx_next(&s_tester, &f);
        if (ts == ISOTP_TX_FRAME) {
            isotp_rx_t r = isotp_rx_frame(&s_server, &f, &fc);
            if (r == ISOTP_RX_FC) {
                g_fc_seen++;
                isotp_tx_fc(&s_tester, &fc);       /* deliver CTS back to tester */
            } else if (r == ISOTP_RX_DONE) {
                break;
            }
        } else if (ts == ISOTP_TX_WAIT_FC) {
            continue;                              /* FC was delivered inline */
        } else {
            break;                                 /* ISOTP_TX_DONE */
        }
    }
    *out = isotp_rx_data(&s_server);
    return isotp_rx_size(&s_server);
}

/* Run one complete request through ISO-TP + UDS; return the response PDU. */
static uint16_t request(uds_t *u, const uint8_t *req, uint16_t len,
                        const uint8_t **resp)
{
    const uint8_t *pdu;
    uint16_t plen = send_to_server(req, len, &pdu);
    return uds_process(u, pdu, plen, resp);
}

int main(void)
{
    bl_image_t img; uint8_t page[64]; uds_t u;
    const uint8_t *r;
    uint16_t n;
    uint8_t data1[6]  = { 0xDE, 0xAD, 0xBE, 0xEF, 0x12, 0x34 };
    uint8_t data2[20];
    for (int i = 0; i < 20; i++) data2[i] = (uint8_t)(0x40 + i);

    memset(mock_flash, 0xAA, 0x10000);
    isotp_init(&s_tester, SRV_TX, SRV_RX, s_tbuf, sizeof s_tbuf);
    isotp_init(&s_server, SRV_RX, SRV_TX, s_sbuf, sizeof s_sbuf);
    bl_image_begin(&img, page);
    uds_init(&u, &img);

    /* --- 1. DiagnosticSessionControl: programmingSession → 0x50 ----------- */
    {
        uint8_t req[] = { 0x10, 0x02 };
        n = request(&u, req, sizeof req, &r);
        CHECK(n == 6);
        CHECK(r[0] == 0x50 && r[1] == 0x02);
    }

    /* --- 2. SecurityAccess: seed then correct key → unlocked -------------- */
    {
        uint8_t seed_req[] = { 0x27, 0x01 };
        n = request(&u, seed_req, sizeof seed_req, &r);
        CHECK(n == 6 && r[0] == 0x67 && r[1] == 0x01);
        uint32_t seed = ((uint32_t)r[2] << 24) | ((uint32_t)r[3] << 16) |
                        ((uint32_t)r[4] << 8) | r[5];
        CHECK(seed == UDS_SECURITY_SEED);

        uint32_t key = seed ^ 0xFFFFFFFFu;             /* trivial documented algo */
        uint8_t key_req[] = { 0x27, 0x02, (uint8_t)(key >> 24), (uint8_t)(key >> 16),
                              (uint8_t)(key >> 8), (uint8_t)key };
        n = request(&u, key_req, sizeof key_req, &r);
        CHECK(n == 2 && r[0] == 0x67 && r[1] == 0x02);
        CHECK(u.unlocked);
    }

    /* --- 3. SecurityAccess: wrong key → NRC 0x35 invalidKey --------------- */
    {
        uds_t u2; bl_image_t img2; uint8_t page2[64];
        bl_image_begin(&img2, page2);
        uds_init(&u2, &img2);
        uint8_t seed_req[] = { 0x27, 0x01 };
        request(&u2, seed_req, sizeof seed_req, &r);
        uint8_t bad[] = { 0x27, 0x02, 0, 0, 0, 0 };
        n = request(&u2, bad, sizeof bad, &r);
        CHECK(n == 3 && r[0] == 0x7F && r[1] == 0x27 && r[2] == 0x35);
        CHECK(!u2.unlocked);
    }

    /* --- 4. RequestDownload at app_base → 0x74 ---------------------------- */
    {
        /* 0x34 dfi=0x00 alfid=0x44 (4-byte addr, 4-byte size) addr=0x2000 size=32 */
        uint8_t req[] = { 0x34, 0x00, 0x44,
                          0x00, 0x00, 0x20, 0x00,         /* memoryAddress */
                          0x00, 0x00, 0x00, 0x20 };       /* memorySize    */
        n = request(&u, req, sizeof req, &r);
        CHECK(n == 4 && r[0] == 0x74);
        CHECK(r[1] == 0x20);                              /* 2 length bytes follow */
        CHECK(((r[2] << 8) | r[3]) == (int)UDS_MAX_BLOCK_LEN);
        CHECK(u.downloading && u.block_seq == 1);
    }

    /* --- 5. TransferData block 1 (single frame) --------------------------- */
    {
        uint8_t req[2 + 6];
        req[0] = 0x36; req[1] = 0x01;
        memcpy(&req[2], data1, sizeof data1);
        n = request(&u, req, sizeof req, &r);
        CHECK(n == 2 && r[0] == 0x76 && r[1] == 0x01);
        CHECK(u.block_seq == 2);
    }

    /* --- 6. TransferData block 2: MULTI-FRAME request (ISO-TP FF+CF) ------ */
    {
        uint8_t req[2 + 20];
        req[0] = 0x36; req[1] = 0x02;
        memcpy(&req[2], data2, sizeof data2);

        int fc_before = g_fc_seen;
        n = request(&u, req, sizeof req, &r);             /* 22 bytes → FF+CF+CF */
        CHECK(g_fc_seen == fc_before + 1);                /* server emitted one FC */
        CHECK(n == 2 && r[0] == 0x76 && r[1] == 0x02);
        CHECK(u.block_seq == 3);
    }

    /* --- 7. TransferData with wrong block counter → NRC 0x24 -------------- */
    {
        uint8_t req[] = { 0x36, 0x09, 0x00, 0x00 };       /* expecting 0x03 */
        n = request(&u, req, sizeof req, &r);
        CHECK(n == 3 && r[0] == 0x7F && r[1] == 0x36 && r[2] == 0x24);
    }

    /* --- 8. RequestTransferExit → 0x77, download closed ------------------- */
    {
        uint8_t req[] = { 0x37 };
        n = request(&u, req, sizeof req, &r);
        CHECK(n == 1 && r[0] == 0x77);
        CHECK(!u.downloading);
        /* The image manager flushes the page on bl_image_end: data is now in flash.
         * Block 1 wrote 6 bytes at app_base, block 2 the next 20 bytes. */
        CHECK(memcmp(&mock_flash[APP_BASE], data1, sizeof data1) == 0);
        CHECK(memcmp(&mock_flash[APP_BASE + 6], data2, sizeof data2) == 0);
    }

    /* --- 9. Service not supported → 0x7F + SID + 0x11 -------------------- */
    {
        uint8_t req[] = { 0x22, 0xF1, 0x90 };             /* ReadDataByIdentifier */
        n = request(&u, req, sizeof req, &r);
        CHECK(n == 3 && r[0] == 0x7F && r[1] == 0x22 && r[2] == 0x11);
    }

    /* --- 10. ECUReset hardReset → 0x51 then complete (jump) -------------- */
    {
        uint8_t req[] = { 0x11, 0x01 };
        n = request(&u, req, sizeof req, &r);
        CHECK(n == 2 && r[0] == 0x51 && r[1] == 0x01);
        CHECK(uds_complete(&u));
    }

    printf("%s: %d checks, %d failures\n",
           g_fails ? "TESTS FAILED" : "ALL TESTS PASSED", g_tests, g_fails);
    return g_fails ? 1 : 0;
}

/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file test_canopen.c
 * \brief Host unit tests for the CANopen SDO download server against the mock HAL.
 *        Exercises expedited + segmented Initiate Download on 0x1F50/1, the server
 *        acks (0x60 / 0x20 with toggle), the payload landing in mock_flash, and an
 *        SDO abort (0x80) on an invalid request. No hardware.
 */
#include "canopen.h"
#include "hal.h"
#include <stdio.h>
#include <string.h>

extern uint8_t mock_flash[];

static int g_tests, g_fails;
#define CHECK(c) do { g_tests++; if (!(c)) { g_fails++; \
    printf("  FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); } } while (0)

#define NODE        CANOPEN_NODE_ID
#define RX_ID       (0x600u + NODE)
#define TX_ID       (0x580u + NODE)
#define APP_BASE    0x2000u

/* Build a request frame (id = SDO rx, 8 data bytes). */
static canopen_frame_t mkreq(uint8_t b0, uint8_t b1, uint8_t b2, uint8_t b3,
                             uint8_t b4, uint8_t b5, uint8_t b6, uint8_t b7)
{
    canopen_frame_t f = { (uint16_t)RX_ID, 8, { b0, b1, b2, b3, b4, b5, b6, b7 } };
    return f;
}

int main(void)
{
    /* --- 1. Expedited download of 4 bytes to 0x1F50/1 --------------------- */
    {
        canopen_t co; bl_image_t img; uint8_t page[64];
        memset(mock_flash, 0xAA, 0x10000);
        bl_image_begin(&img, page);
        canopen_init(&co, &img, NODE);

        uint8_t d[4] = { 0x11, 0x22, 0x33, 0x44 };
        /* cmd 0x23 = initiate download, expedited, size indicated, n=0 (4 bytes) */
        canopen_frame_t req = mkreq(0x23, 0x50, 0x1F, 0x01, d[0], d[1], d[2], d[3]);
        canopen_frame_t resp;
        bool got = canopen_feed(&co, &req, &resp);
        CHECK(got);
        CHECK(resp.id == TX_ID);
        CHECK(resp.data[0] == 0x60);                 /* initiate download ack */
        CHECK(resp.data[1] == 0x50 && resp.data[2] == 0x1F && resp.data[3] == 0x01);
        CHECK(memcmp(&mock_flash[APP_BASE], d, 4) == 0);   /* landed in flash */
        CHECK(canopen_complete(&co));                /* small object: done    */
    }

    /* --- 2. Segmented download: initiate + two segments ------------------- */
    {
        canopen_t co; bl_image_t img; uint8_t page[64];
        memset(mock_flash, 0xAA, 0x10000);
        bl_image_begin(&img, page);
        canopen_init(&co, &img, NODE);

        uint8_t payload[10];
        for (int i = 0; i < 10; i++) payload[i] = (uint8_t)(0x50 + i);

        /* Initiate (segmented, size indicated): cmd 0x21, size=10 little-endian */
        canopen_frame_t req = mkreq(0x21, 0x50, 0x1F, 0x01, 10, 0, 0, 0);
        canopen_frame_t resp;
        CHECK(canopen_feed(&co, &req, &resp));
        CHECK(resp.data[0] == 0x60);

        /* Segment 1: toggle=0, 7 data bytes, not last. cmd 0x00. */
        req = mkreq(0x00, payload[0], payload[1], payload[2], payload[3],
                    payload[4], payload[5], payload[6]);
        CHECK(canopen_feed(&co, &req, &resp));
        CHECK(resp.data[0] == 0x20);                 /* segment ack, t=0 */

        /* Segment 2: toggle=1, 3 data bytes, last. n=(7-3)=4, c=1 → cmd 0x1D. */
        uint8_t cmd2 = (uint8_t)((1u << 4) | (4u << 1) | 1u);   /* 0x1D */
        req = mkreq(cmd2, payload[7], payload[8], payload[9], 0, 0, 0, 0);
        CHECK(canopen_feed(&co, &req, &resp));
        CHECK(resp.data[0] == 0x30);                 /* segment ack, t=1 (0x20|0x10) */
        CHECK(canopen_complete(&co));                /* last segment → done */
        CHECK(memcmp(&mock_flash[APP_BASE], payload, 10) == 0);
    }

    /* --- 3. Toggle error on a segment → abort ---------------------------- */
    {
        canopen_t co; bl_image_t img; uint8_t page[64];
        bl_image_begin(&img, page);
        canopen_init(&co, &img, NODE);
        canopen_frame_t req = mkreq(0x21, 0x50, 0x1F, 0x01, 8, 0, 0, 0);
        canopen_frame_t resp;
        canopen_feed(&co, &req, &resp);
        /* Wrong toggle: expected t=0, send t=1 (cmd 0x10) → abort. */
        req = mkreq(0x10, 1, 2, 3, 4, 5, 6, 7);
        CHECK(canopen_feed(&co, &req, &resp));
        CHECK(resp.data[0] == 0x80);                 /* SDO abort */
    }

    /* --- 4. Invalid request: download to a non-existent object → abort ---- */
    {
        canopen_t co; bl_image_t img; uint8_t page[64];
        bl_image_begin(&img, page);
        canopen_init(&co, &img, NODE);
        /* Initiate download to index 0x1234 (not a program object). */
        canopen_frame_t req = mkreq(0x23, 0x34, 0x12, 0x01, 1, 2, 3, 4);
        canopen_frame_t resp;
        CHECK(canopen_feed(&co, &req, &resp));
        CHECK(resp.data[0] == 0x80);                 /* SDO abort */
        CHECK(resp.data[1] == 0x34 && resp.data[2] == 0x12);   /* echoes index */
        /* abort code 0x06020000 (object does not exist), little-endian */
        CHECK(resp.data[4] == 0x00 && resp.data[5] == 0x00 &&
              resp.data[6] == 0x02 && resp.data[7] == 0x06);
    }

    /* --- 5. Program Control start (0x1F51/1 = 0x01) → jump requested ------ */
    {
        canopen_t co; bl_image_t img; uint8_t page[64];
        bl_image_begin(&img, page);
        canopen_init(&co, &img, NODE);
        /* Expedited 1-byte write of value 0x01 (start): cmd 0x2F. */
        canopen_frame_t req = mkreq(0x2F, 0x51, 0x1F, 0x01, 0x01, 0, 0, 0);
        canopen_frame_t resp;
        CHECK(canopen_feed(&co, &req, &resp));
        CHECK(resp.data[0] == 0x60);                 /* initiate ack */
        CHECK(co.jump);
        CHECK(canopen_complete(&co));
    }

    /* --- 6. Frame for another COB-id is ignored (no response) ------------- */
    {
        canopen_t co; bl_image_t img; uint8_t page[64];
        bl_image_begin(&img, page);
        canopen_init(&co, &img, NODE);
        canopen_frame_t req = mkreq(0x23, 0x50, 0x1F, 0x01, 1, 2, 3, 4);
        req.id = 0x123;                              /* not our SDO rx id */
        canopen_frame_t resp;
        CHECK(canopen_feed(&co, &req, &resp) == false);
    }

    printf("%s: %d checks, %d failures\n",
           g_fails ? "TESTS FAILED" : "ALL TESTS PASSED", g_tests, g_fails);
    return g_fails ? 1 : 0;
}

/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file test_xcp.c
 * \brief Host unit tests for the XCP slave flash-programming engine against the
 *        mock HAL. Exercises the standard PGM sequence CONNECT -> PROGRAM_START
 *        -> SET_MTA -> PROGRAM -> PROGRAM_RESET (payload landing in mock_flash),
 *        PROGRAM_CLEAR erase, GET_STATUS, and error replies (0xFE). No hardware.
 */
#include "xcp.h"
#include "hal.h"
#include <stdio.h>
#include <string.h>

extern uint8_t mock_flash[];

static int g_tests, g_fails;
#define CHECK(c) do { g_tests++; if (!(c)) { g_fails++; \
    printf("  FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); } } while (0)

#define APP_BASE  0x2000u

/* Feed one command packet; returns response length (resp filled). */
static uint8_t feed(xcp_t *x, const uint8_t *req, uint8_t reqlen, uint8_t *resp)
{
    uint8_t resplen = 0;
    (void)xcp_feed(x, req, reqlen, resp, &resplen);
    return resplen;
}

int main(void)
{
    /* --- 1. Full programming sequence ------------------------------------- */
    {
        xcp_t x; bl_image_t img; uint8_t page[64];
        uint8_t resp[8];
        memset(mock_flash, 0xAA, 0x10000);
        bl_image_begin(&img, page);
        xcp_init(&x, &img);

        /* CONNECT (0xFF) -> positive response announcing PGM resource. */
        uint8_t connect[] = { XCP_CMD_CONNECT, 0x00 };
        uint8_t n = feed(&x, connect, sizeof connect, resp);
        CHECK(n == 8);
        CHECK(resp[0] == XCP_PID_RES);
        CHECK((resp[1] & XCP_RESOURCE_PGM) != 0);   /* PGM supported */
        CHECK(resp[3] == XCP_MAX_CTO);

        /* PROGRAM_START (0xD2) -> positive response with PGM params. */
        uint8_t pstart[] = { XCP_CMD_PROGRAM_START };
        n = feed(&x, pstart, sizeof pstart, resp);
        CHECK(n == 7);
        CHECK(resp[0] == XCP_PID_RES);

        /* PROGRAM_CLEAR (0xD1): erase the app region (range from MTA). */
        /* SET_MTA(app_base) first so the clear/seek is in range. */
        uint8_t setmta[] = { XCP_CMD_SET_MTA, 0, 0, 0,
                             (uint8_t)APP_BASE, (uint8_t)(APP_BASE >> 8),
                             (uint8_t)(APP_BASE >> 16), (uint8_t)(APP_BASE >> 24) };
        n = feed(&x, setmta, sizeof setmta, resp);
        CHECK(n == 1);
        CHECK(resp[0] == XCP_PID_RES);
        CHECK(x.mta == APP_BASE);

        uint8_t pclear[] = { XCP_CMD_PROGRAM_CLEAR, 0x00, 0, 0, 0x00, 0x10, 0, 0 };
        n = feed(&x, pclear, sizeof pclear, resp);
        CHECK(n == 1);
        CHECK(resp[0] == XCP_PID_RES);
        CHECK(mock_flash[APP_BASE] == 0xFF);        /* erased to 0xFF */

        /* PROGRAM (0xD0): write 6 elements (bytes) at the MTA. */
        uint8_t payload[6] = { 0x11, 0x22, 0x33, 0x44, 0x55, 0x66 };
        uint8_t prog[8] = { XCP_CMD_PROGRAM, 6,
                            payload[0], payload[1], payload[2],
                            payload[3], payload[4], payload[5] };
        n = feed(&x, prog, sizeof prog, resp);
        CHECK(n == 1);
        CHECK(resp[0] == XCP_PID_RES);
        CHECK(x.mta == APP_BASE + 6);               /* MTA auto-incremented */

        /* PROGRAM_NEXT (0xDA): continue with 2 more bytes. */
        uint8_t more[2] = { 0x77, 0x88 };
        uint8_t pnext[4] = { XCP_CMD_PROGRAM_NEXT, 2, more[0], more[1] };
        n = feed(&x, pnext, sizeof pnext, resp);
        CHECK(n == 1);
        CHECK(resp[0] == XCP_PID_RES);

        /* PROGRAM_RESET (0xCF): flush + complete. */
        CHECK(!xcp_complete(&x));
        uint8_t preset[] = { XCP_CMD_PROGRAM_RESET };
        n = feed(&x, preset, sizeof preset, resp);
        CHECK(n == 1);
        CHECK(resp[0] == XCP_PID_RES);
        CHECK(xcp_complete(&x));

        /* Payload landed in mock_flash at the app base after the flush. */
        CHECK(memcmp(&mock_flash[APP_BASE], payload, 6) == 0);
        CHECK(mock_flash[APP_BASE + 6] == 0x77 && mock_flash[APP_BASE + 7] == 0x88);
    }

    /* --- 2. GET_STATUS minimal response ----------------------------------- */
    {
        xcp_t x; bl_image_t img; uint8_t page[64];
        uint8_t resp[8];
        bl_image_begin(&img, page);
        xcp_init(&x, &img);
        uint8_t connect[] = { XCP_CMD_CONNECT };
        feed(&x, connect, sizeof connect, resp);
        uint8_t gs[] = { XCP_CMD_GET_STATUS };
        uint8_t n = feed(&x, gs, sizeof gs, resp);
        CHECK(n == 6);
        CHECK(resp[0] == XCP_PID_RES);
    }

    /* --- 3. Unknown command -> error 0xFE + ERR_CMD_UNKNOWN ---------------- */
    {
        xcp_t x; bl_image_t img; uint8_t page[64];
        uint8_t resp[8];
        bl_image_begin(&img, page);
        xcp_init(&x, &img);
        uint8_t bad[] = { 0x55 };                   /* not an XCP command PID */
        uint8_t n = feed(&x, bad, sizeof bad, resp);
        CHECK(n == 2);
        CHECK(resp[0] == XCP_PID_ERR);
        CHECK(resp[1] == XCP_ERR_CMD_UNKNOWN);
    }

    /* --- 4. Sequence error: PROGRAM before PROGRAM_START ------------------- */
    {
        xcp_t x; bl_image_t img; uint8_t page[64];
        uint8_t resp[8];
        bl_image_begin(&img, page);
        xcp_init(&x, &img);
        uint8_t connect[] = { XCP_CMD_CONNECT };
        feed(&x, connect, sizeof connect, resp);
        uint8_t prog[] = { XCP_CMD_PROGRAM, 1, 0x99 };
        uint8_t n = feed(&x, prog, sizeof prog, resp);
        CHECK(n == 2);
        CHECK(resp[0] == XCP_PID_ERR);
        CHECK(resp[1] == XCP_ERR_SEQUENCE);
    }

    /* --- 5. SET_MTA out of range -> ERR_OUT_OF_RANGE ---------------------- */
    {
        xcp_t x; bl_image_t img; uint8_t page[64];
        uint8_t resp[8];
        bl_image_begin(&img, page);
        xcp_init(&x, &img);
        uint8_t connect[] = { XCP_CMD_CONNECT };
        feed(&x, connect, sizeof connect, resp);
        /* Address 0x0000 is in the bootloader region (below app_base). */
        uint8_t setmta[] = { XCP_CMD_SET_MTA, 0, 0, 0, 0, 0, 0, 0 };
        uint8_t n = feed(&x, setmta, sizeof setmta, resp);
        CHECK(n == 2);
        CHECK(resp[0] == XCP_PID_ERR);
        CHECK(resp[1] == XCP_ERR_OUT_OF_RANGE);
    }

    printf("%s: %d checks, %d failures\n",
           g_fails ? "TESTS FAILED" : "ALL TESTS PASSED", g_tests, g_fails);
    return g_fails ? 1 : 0;
}

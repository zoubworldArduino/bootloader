/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file test_stk500.c
 * \brief Host unit tests for the STK500v2 (AVR068) engine against the mock HAL.
 *        Frames real messages, feeds them byte-by-byte, and checks the answers
 *        and that PROGRAM_FLASH_ISP actually reaches flash. No hardware.
 */
#include "stk500.h"
#include "bl_protocol.h"
#include "hal.h"
#include <stdio.h>
#include <string.h>

extern uint8_t mock_flash[];

static int g_tests, g_fails;
#define CHECK(cond) do { g_tests++; if (!(cond)) { \
    g_fails++; printf("  FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); } } while (0)

static uint8_t cap[512]; static int capn;
static bl_status_t cap_emit(uint8_t c) { if (capn < (int)sizeof cap) cap[capn++] = c; return BL_OK; }

/* Frame a STK500v2 body and feed it to the engine. */
static void feed_msg(stk500_t *s, const uint8_t *body, uint16_t len)
{
    uint8_t ck = 0;
    uint8_t hdr[5] = { 0x1B, 0x10, (uint8_t)(len >> 8), (uint8_t)(len & 0xFF), 0x0E };
    for (int i = 0; i < 5; i++) { ck ^= hdr[i]; stk500_feed(s, hdr[i]); }
    for (uint16_t i = 0; i < len; i++) { ck ^= body[i]; stk500_feed(s, body[i]); }
    stk500_feed(s, ck);
}

/* True if the last captured response body carries status CMD_OK (offset 6). */
static int last_ok(uint8_t expect_cmd)
{
    return capn >= 7 && cap[5] == expect_cmd && cap[6] == STK_STATUS_CMD_OK;
}

int main(void)
{
    stk500_t s; bl_image_t img; uint8_t page[64];
    bl_image_begin(&img, page);
    stk500_init(&s, STK500_V2, cap_emit, &img);

    /* SIGN_ON returns "AVRISP_2". */
    uint8_t sign[] = { STK_CMD_SIGN_ON };
    capn = 0; feed_msg(&s, sign, sizeof sign);
    CHECK(memmem(cap, capn, "AVRISP_2", 8) != NULL);

    /* ENTER_PROGMODE. */
    uint8_t enter[] = { STK_CMD_ENTER_PROGMODE_ISP, 0,0,0,0,0,0,0,0,0,0 };
    capn = 0; feed_msg(&s, enter, sizeof enter);
    CHECK(last_ok(STK_CMD_ENTER_PROGMODE_ISP));

    /* Erase app region. */
    CHECK(bl_app_erase(hal_memmap()) == BL_OK);

    /* LOAD_ADDRESS word 0x1000 -> byte 0x2000 (= app_base). */
    uint8_t la[] = { STK_CMD_LOAD_ADDRESS, 0x00, 0x00, 0x10, 0x00 };
    capn = 0; feed_msg(&s, la, sizeof la);
    CHECK(last_ok(STK_CMD_LOAD_ADDRESS));

    /* PROGRAM_FLASH_ISP, 8 data bytes. */
    uint8_t prog[10 + 8] = { STK_CMD_PROGRAM_FLASH_ISP, 0x00, 0x08, 0,0, 0,0,0, 0,0 };
    for (int i = 0; i < 8; i++) prog[10 + i] = (uint8_t)(0xA0 + i);
    capn = 0; feed_msg(&s, prog, sizeof prog);
    CHECK(last_ok(STK_CMD_PROGRAM_FLASH_ISP));

    /* LEAVE_PROGMODE flushes the partial page. */
    uint8_t leave[] = { STK_CMD_LEAVE_PROGMODE_ISP, 0, 0 };
    capn = 0; feed_msg(&s, leave, sizeof leave);
    CHECK(last_ok(STK_CMD_LEAVE_PROGMODE_ISP));

    /* The 8 bytes really reached flash at 0x2000. */
    for (int i = 0; i < 8; i++) CHECK(mock_flash[0x2000 + i] == (uint8_t)(0xA0 + i));

    /* READ_FLASH_ISP reads them back. */
    s.address = 0x2000;
    uint8_t rd[] = { STK_CMD_READ_FLASH_ISP, 0x00, 0x08, 0x20 };
    capn = 0; feed_msg(&s, rd, sizeof rd);
    CHECK(capn >= 7 && cap[5] == STK_CMD_READ_FLASH_ISP && cap[6] == STK_STATUS_CMD_OK);
    CHECK(cap[7] == 0xA0 && cap[14] == 0xA7);   /* data bytes in the response body */

    /* A corrupt checksum is ignored (no response). */
    capn = 0;
    stk500_feed(&s, 0x1B); stk500_feed(&s, 0x10); stk500_feed(&s, 0x00);
    stk500_feed(&s, 0x01); stk500_feed(&s, 0x0E); stk500_feed(&s, STK_CMD_SIGN_ON);
    stk500_feed(&s, 0xFF);   /* wrong checksum */
    CHECK(capn == 0);

    if (g_fails == 0) printf("ALL TESTS PASSED: %d checks, 0 failures\n", g_tests);
    else { printf("FAILED: %d/%d checks failed\n", g_fails, g_tests); return 1; }
    return 0;
}

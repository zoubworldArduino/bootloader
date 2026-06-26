/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file test_modbus.c
 * \brief Host unit tests for the Modbus RTU bootloader server against the mock HAL.
 *        Exercises FC 0x10 Write Multiple Registers streaming known bytes into
 *        mock_flash, the CONTROL erase + GO (complete) control registers, an
 *        unknown function code → exception 0x80|FC, and rejection of a bad CRC.
 *        No hardware.
 */
#include "modbus.h"
#include "hal.h"
#include <stdio.h>
#include <string.h>

extern uint8_t mock_flash[];

static int g_tests, g_fails;
#define CHECK(c) do { g_tests++; if (!(c)) { g_fails++; \
    printf("  FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); } } while (0)

#define ADDR      MODBUS_SLAVE_ADDR
#define APP_BASE  0x2000u

/* Reference CRC-16/Modbus (poly 0xA001 reflected, init 0xFFFF) for building frames. */
static uint16_t mb_crc(const uint8_t *d, uint16_t n)
{
    uint16_t crc = 0xFFFFu;
    for (uint16_t i = 0; i < n; i++) {
        crc ^= d[i];
        for (int b = 0; b < 8; b++)
            crc = (crc & 1u) ? (uint16_t)((crc >> 1) ^ 0xA001u) : (uint16_t)(crc >> 1);
    }
    return crc;
}

/* Append the little-endian CRC after \p n PDU bytes; return the full ADU length. */
static uint16_t frame(uint8_t *b, uint16_t n)
{
    uint16_t c = mb_crc(b, n);
    b[n]     = (uint8_t)c;
    b[n + 1] = (uint8_t)(c >> 8);
    return (uint16_t)(n + 2);
}

int main(void)
{
    /* --- 1. Erase + Write Multiple Registers + GO, bytes land in flash ----- */
    {
        modbus_t m; bl_image_t img; uint8_t page[64];
        memset(mock_flash, 0xAA, 0x10000);
        bl_image_begin(&img, page);
        modbus_init(&m, &img, ADDR);

        uint8_t req[MODBUS_RTU_MAX], resp[MODBUS_RTU_MAX]; uint16_t rl, n;

        /* CONTROL = erase (FC 0x06, reg 0x0000, val 0x0001). */
        uint8_t e[] = { ADDR, MODBUS_FC_WRITE_SINGLE, 0x00, 0x00, 0x00, 0x01 };
        memcpy(req, e, sizeof e); n = frame(req, sizeof e);
        CHECK(modbus_feed(&m, req, n, resp, &rl));
        CHECK(resp[0] == ADDR && resp[1] == MODBUS_FC_WRITE_SINGLE);
        CHECK(m.erased);
        CHECK(mock_flash[APP_BASE] == 0xFF);     /* region erased to 0xFF */

        /* Write Multiple Registers: start 0x0000, qty 4 (8 bytes of payload). */
        uint8_t payload[8] = { 0xDE, 0xAD, 0xBE, 0xEF, 0x01, 0x02, 0x03, 0x04 };
        uint8_t w[7 + 8];
        w[0] = ADDR; w[1] = MODBUS_FC_WRITE_MULTIPLE;
        w[2] = 0x00; w[3] = 0x00;                /* start register   */
        w[4] = 0x00; w[5] = 0x04;                /* quantity = 4     */
        w[6] = 8;                                /* byte count = 8   */
        memcpy(&w[7], payload, 8);
        memcpy(req, w, sizeof w); n = frame(req, sizeof w);
        CHECK(modbus_feed(&m, req, n, resp, &rl));
        /* Reply echoes addr+FC+start+qty (6 PDU bytes + 2 CRC). */
        CHECK(rl == 8);
        CHECK(resp[0] == ADDR && resp[1] == MODBUS_FC_WRITE_MULTIPLE);
        CHECK(resp[4] == 0x00 && resp[5] == 0x04);
        /* Response CRC must validate. */
        CHECK(mb_crc(resp, 6) == (uint16_t)(resp[6] | (resp[7] << 8)));

        /* GO = run (FC 0x06, reg 0x0001, val 0x0001) → flush + complete. */
        uint8_t g[] = { ADDR, MODBUS_FC_WRITE_SINGLE, 0x00, 0x01, 0x00, 0x01 };
        memcpy(req, g, sizeof g); n = frame(req, sizeof g);
        CHECK(modbus_feed(&m, req, n, resp, &rl));
        CHECK(modbus_complete(&m));

        /* Streamed bytes (big-endian register order) now in flash. */
        CHECK(memcmp(&mock_flash[APP_BASE], payload, 8) == 0);
    }

    /* --- 2. Read Holding: STATUS + VERSION -------------------------------- */
    {
        modbus_t m; bl_image_t img; uint8_t page[64];
        bl_image_begin(&img, page);
        modbus_init(&m, &img, ADDR);

        uint8_t req[MODBUS_RTU_MAX], resp[MODBUS_RTU_MAX]; uint16_t rl, n;
        /* Read 2 regs from 0x0002 (STATUS, VERSION). */
        uint8_t r[] = { ADDR, MODBUS_FC_READ_HOLDING, 0x00, 0x02, 0x00, 0x02 };
        memcpy(req, r, sizeof r); n = frame(req, sizeof r);
        CHECK(modbus_feed(&m, req, n, resp, &rl));
        CHECK(resp[1] == MODBUS_FC_READ_HOLDING && resp[2] == 4);
        CHECK(resp[3] == 0x00 && resp[4] == MODBUS_STATUS_IDLE);             /* STATUS  */
        CHECK(((resp[5] << 8) | resp[6]) == MODBUS_VERSION);                 /* VERSION */
    }

    /* --- 3. Unknown function code → exception 0x80|FC, code 0x01 ----------- */
    {
        modbus_t m; bl_image_t img; uint8_t page[64];
        bl_image_begin(&img, page);
        modbus_init(&m, &img, ADDR);

        uint8_t req[MODBUS_RTU_MAX], resp[MODBUS_RTU_MAX]; uint16_t rl, n;
        uint8_t u[] = { ADDR, 0x42, 0x00, 0x00 };   /* FC 0x42 unsupported */
        memcpy(req, u, sizeof u); n = frame(req, sizeof u);
        CHECK(modbus_feed(&m, req, n, resp, &rl));
        CHECK(resp[0] == ADDR);
        CHECK(resp[1] == (0x42u | MODBUS_EXC_FLAG));            /* 0xC2 */
        CHECK(resp[2] == MODBUS_EX_ILLEGAL_FUNCTION);          /* 0x01 */
        CHECK(rl == 5);                                         /* addr fc code crc(2) */
    }

    /* --- 4. Unknown register on FC 0x06 → exception 0x02 ------------------- */
    {
        modbus_t m; bl_image_t img; uint8_t page[64];
        bl_image_begin(&img, page);
        modbus_init(&m, &img, ADDR);

        uint8_t req[MODBUS_RTU_MAX], resp[MODBUS_RTU_MAX]; uint16_t rl, n;
        uint8_t w[] = { ADDR, MODBUS_FC_WRITE_SINGLE, 0x12, 0x34, 0x00, 0x01 };
        memcpy(req, w, sizeof w); n = frame(req, sizeof w);
        CHECK(modbus_feed(&m, req, n, resp, &rl));
        CHECK(resp[1] == (MODBUS_FC_WRITE_SINGLE | MODBUS_EXC_FLAG));
        CHECK(resp[2] == MODBUS_EX_ILLEGAL_DATA_ADDR);
    }

    /* --- 5. Bad CRC → silently ignored (no response) ---------------------- */
    {
        modbus_t m; bl_image_t img; uint8_t page[64];
        bl_image_begin(&img, page);
        modbus_init(&m, &img, ADDR);

        uint8_t req[MODBUS_RTU_MAX], resp[MODBUS_RTU_MAX]; uint16_t rl, n;
        uint8_t g[] = { ADDR, MODBUS_FC_WRITE_SINGLE, 0x00, 0x01, 0x00, 0x01 };
        memcpy(req, g, sizeof g); n = frame(req, sizeof g);
        req[n - 1] ^= 0xFF;                       /* corrupt the CRC high byte */
        CHECK(modbus_feed(&m, req, n, resp, &rl) == false);
        CHECK(rl == 0);
        CHECK(!modbus_complete(&m));              /* GO must NOT have taken effect */
    }

    /* --- 6. Address mismatch → ignored ------------------------------------ */
    {
        modbus_t m; bl_image_t img; uint8_t page[64];
        bl_image_begin(&img, page);
        modbus_init(&m, &img, ADDR);

        uint8_t req[MODBUS_RTU_MAX], resp[MODBUS_RTU_MAX]; uint16_t rl, n;
        uint8_t r[] = { (uint8_t)(ADDR + 1), MODBUS_FC_READ_HOLDING,
                        0x00, 0x02, 0x00, 0x01 };
        memcpy(req, r, sizeof r); n = frame(req, sizeof r);
        CHECK(modbus_feed(&m, req, n, resp, &rl) == false);
    }

    /* --- 7. Broadcast write acted on but not answered --------------------- */
    {
        modbus_t m; bl_image_t img; uint8_t page[64];
        bl_image_begin(&img, page);
        modbus_init(&m, &img, ADDR);

        uint8_t req[MODBUS_RTU_MAX], resp[MODBUS_RTU_MAX]; uint16_t rl, n;
        uint8_t g[] = { MODBUS_BROADCAST, MODBUS_FC_WRITE_SINGLE,
                        0x00, 0x01, 0x00, 0x01 };
        memcpy(req, g, sizeof g); n = frame(req, sizeof g);
        CHECK(modbus_feed(&m, req, n, resp, &rl) == false);   /* no reply       */
        CHECK(modbus_complete(&m));                           /* but GO applied */
    }

    printf("%s: %d checks, %d failures\n",
           g_fails ? "TESTS FAILED" : "ALL TESTS PASSED", g_tests, g_fails);
    return g_fails ? 1 : 0;
}

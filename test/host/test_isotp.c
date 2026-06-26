/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file test_isotp.c
 * \brief Host unit tests for the ISO-TP (ISO 15765-2) transport layer alone.
 *        Covers Single Frame, First Frame + Flow Control + Consecutive Frames
 *        reassembly, TX segmentation (SF and FF/FC/CF), and the 4-bit sequence
 *        number 15→0 rollover on a long PDU. No hardware.
 */
#include "isotp.h"
#include <stdio.h>
#include <string.h>

static int g_tests, g_fails;
#define CHECK(c) do { g_tests++; if (!(c)) { g_fails++; \
    printf("  FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); } } while (0)

#define RX_ID  0x7E0u
#define TX_ID  0x7E8u

static isotp_frame_t mk(uint16_t id, uint8_t b0, uint8_t b1, uint8_t b2, uint8_t b3,
                        uint8_t b4, uint8_t b5, uint8_t b6, uint8_t b7)
{
    isotp_frame_t f = { id, 8, { b0, b1, b2, b3, b4, b5, b6, b7 } };
    return f;
}

int main(void)
{
    /* --- 1. Single Frame reassembly -------------------------------------- */
    {
        isotp_t t; uint8_t buf[64];
        isotp_init(&t, RX_ID, TX_ID, buf, sizeof buf);
        isotp_frame_t in = mk(RX_ID, 0x03, 0x10, 0x02, 0, 0, 0, 0, 0), out;
        isotp_rx_t r = isotp_rx_frame(&t, &in, &out);
        CHECK(r == ISOTP_RX_DONE);
        CHECK(isotp_rx_size(&t) == 3);
        CHECK(isotp_rx_data(&t)[0] == 0x10 && isotp_rx_data(&t)[1] == 0x02);
    }

    /* --- 2. FF + FC + CF reassembly of a 20-byte PDU --------------------- */
    {
        isotp_t t; uint8_t buf[64];
        isotp_init(&t, RX_ID, TX_ID, buf, sizeof buf);
        uint8_t pdu[20];
        for (int i = 0; i < 20; i++) pdu[i] = (uint8_t)(0xA0 + i);

        /* First Frame: total length 20, first 6 data bytes. */
        isotp_frame_t ff = mk(RX_ID, 0x10, 20, pdu[0], pdu[1], pdu[2], pdu[3],
                              pdu[4], pdu[5]), out;
        isotp_rx_t r = isotp_rx_frame(&t, &ff, &out);
        CHECK(r == ISOTP_RX_FC);
        CHECK(out.id == TX_ID && out.data[0] == 0x30);     /* CTS, BS=0, STmin=0 */

        /* CF1 sn=1: next 7 bytes (6..12). */
        isotp_frame_t cf1 = mk(RX_ID, 0x21, pdu[6], pdu[7], pdu[8], pdu[9],
                               pdu[10], pdu[11], pdu[12]);
        CHECK(isotp_rx_frame(&t, &cf1, &out) == ISOTP_RX_NONE);

        /* CF2 sn=2: last 7 bytes (13..19). */
        isotp_frame_t cf2 = mk(RX_ID, 0x22, pdu[13], pdu[14], pdu[15], pdu[16],
                               pdu[17], pdu[18], pdu[19]);
        CHECK(isotp_rx_frame(&t, &cf2, &out) == ISOTP_RX_DONE);
        CHECK(isotp_rx_size(&t) == 20);
        CHECK(memcmp(isotp_rx_data(&t), pdu, 20) == 0);
    }

    /* --- 3. TX segmentation: SF for a short PDU -------------------------- */
    {
        isotp_t t; uint8_t buf[8];
        isotp_init(&t, RX_ID, TX_ID, buf, sizeof buf);
        uint8_t pdu[3] = { 0x50, 0x02, 0x00 };
        isotp_tx_begin(&t, pdu, 3);
        isotp_frame_t f;
        CHECK(isotp_tx_next(&t, &f) == ISOTP_TX_FRAME);
        CHECK(f.id == TX_ID && f.data[0] == 0x03);
        CHECK(f.data[1] == 0x50 && f.data[2] == 0x02 && f.data[3] == 0x00);
        CHECK(isotp_tx_next(&t, &f) == ISOTP_TX_DONE);
    }

    /* --- 4. TX segmentation: FF, wait FC, then CFs ---------------------- */
    {
        isotp_t t; uint8_t buf[8];
        isotp_init(&t, RX_ID, TX_ID, buf, sizeof buf);
        uint8_t pdu[16];
        for (int i = 0; i < 16; i++) pdu[i] = (uint8_t)i;
        isotp_tx_begin(&t, pdu, 16);
        isotp_frame_t f;

        CHECK(isotp_tx_next(&t, &f) == ISOTP_TX_FRAME);      /* FF */
        CHECK(f.data[0] == 0x10 && f.data[1] == 16);
        CHECK(isotp_tx_next(&t, &f) == ISOTP_TX_WAIT_FC);

        isotp_frame_t fc = mk(TX_ID, 0x30, 0, 0, 0, 0, 0, 0, 0);
        CHECK(isotp_tx_fc(&t, &fc) == BL_OK);

        CHECK(isotp_tx_next(&t, &f) == ISOTP_TX_FRAME);      /* CF1 sn=1 */
        CHECK(f.data[0] == 0x21);
        CHECK(isotp_tx_next(&t, &f) == ISOTP_TX_FRAME);      /* CF2 sn=2 */
        CHECK(f.data[0] == 0x22);
        CHECK(isotp_tx_next(&t, &f) == ISOTP_TX_DONE);
    }

    /* --- 5. Sequence-number 15→0 rollover on a long PDU ------------------ */
    {
        isotp_t t; uint8_t buf[256];
        isotp_init(&t, RX_ID, TX_ID, buf, sizeof buf);
        uint16_t total = 200;                                /* needs >16 frames */
        uint8_t pdu[200];
        for (int i = 0; i < total; i++) pdu[i] = (uint8_t)(i * 7 + 1);

        isotp_frame_t in, out;
        /* FF carries the first 6 bytes. */
        in = mk(RX_ID, (uint8_t)(0x10 | ((total >> 8) & 0x0F)), (uint8_t)total,
                pdu[0], pdu[1], pdu[2], pdu[3], pdu[4], pdu[5]);
        CHECK(isotp_rx_frame(&t, &in, &out) == ISOTP_RX_FC);

        uint16_t idx = 6;
        uint8_t sn = 1;
        isotp_rx_t r = ISOTP_RX_NONE;
        while (idx < total) {
            isotp_frame_t cf = mk(RX_ID, (uint8_t)(0x20 | (sn & 0x0F)),
                                  0, 0, 0, 0, 0, 0, 0);
            uint16_t take = (total - idx) < 7 ? (total - idx) : 7;
            for (uint16_t i = 0; i < take; i++) cf.data[1 + i] = pdu[idx + i];
            r = isotp_rx_frame(&t, &cf, &out);
            idx += take;
            sn = (uint8_t)((sn + 1) & 0x0F);                 /* mirror 15→0 */
        }
        CHECK(r == ISOTP_RX_DONE);
        CHECK(isotp_rx_size(&t) == total);
        CHECK(memcmp(isotp_rx_data(&t), pdu, total) == 0);   /* rollover survived */
    }

    /* --- 6. Frame for another id is ignored ------------------------------ */
    {
        isotp_t t; uint8_t buf[16];
        isotp_init(&t, RX_ID, TX_ID, buf, sizeof buf);
        isotp_frame_t in = mk(0x123, 0x03, 1, 2, 3, 0, 0, 0, 0), out;
        CHECK(isotp_rx_frame(&t, &in, &out) == ISOTP_RX_IGNORE);
    }

    printf("%s: %d checks, %d failures\n",
           g_fails ? "TESTS FAILED" : "ALL TESTS PASSED", g_tests, g_fails);
    return g_fails ? 1 : 0;
}

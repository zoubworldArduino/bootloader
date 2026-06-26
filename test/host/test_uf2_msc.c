/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file test_uf2_msc.c
 * \brief Host tests for the UF2 MSC bulk-only transport: CBW/CSW framing, INQUIRY,
 *        and a WRITE10 that routes a UF2 sector to flash via the image manager.
 */
#include "uf2.h"
#include "hal.h"
#include <stdio.h>
#include <string.h>

extern uint8_t mock_flash[];
extern uint8_t mock_bulk_in[]; extern uint16_t mock_bulk_in_len;
void mock_usbd_reset_capture(void);
void mock_usbd_set_bulk_out(const uint8_t *d, uint16_t n);

static int g_tests, g_fails;
#define CHECK(c) do { g_tests++; if(!(c)){g_fails++; printf("  FAIL %s:%d %s\n",__FILE__,__LINE__,#c);} } while(0)

static void wr32(uint8_t *p, uint32_t v){ p[0]=v;p[1]=v>>8;p[2]=v>>16;p[3]=v>>24; }
static void wr32be(uint8_t *p, uint32_t v){ p[0]=v>>24;p[1]=v>>16;p[2]=v>>8;p[3]=v; }

/* Build a 31-byte CBW carrying a SCSI command block. */
static void cbw(uint8_t *c, uint32_t tag, uint32_t dlen, uint8_t dir, const uint8_t *cmd, int clen)
{
    memset(c, 0, 31);
    memcpy(c, "USBC", 4); wr32(c+4, tag); wr32(c+8, dlen);
    c[12] = dir; c[13] = 0; c[14] = (uint8_t)clen;
    memcpy(c+15, cmd, clen);
}

int main(void)
{
    uint8_t page[64]; bl_image_t img;
    bl_addr_t base = hal_memmap()->app_base;

    /* U1: INQUIRY -> 36-byte data then a CSW (status 0). */
    mock_usbd_reset_capture();
    uint8_t inq_cmd[6] = { 0x12,0,0,0,36,0 };
    uint8_t c[31]; cbw(c, 0x11, 36, 0x80, inq_cmd, 6);
    mock_usbd_set_bulk_out(c, 31);
    uf2_msc_task();                 /* CBW -> INQUIRY data */
    uf2_msc_task();                 /* -> CSW */
    CHECK(mock_bulk_in_len == 36 + 13);
    CHECK(mock_bulk_in[0] == 0x00);                 /* INQUIRY: direct-access dev */
    CHECK(memcmp(mock_bulk_in + 36, "USBS", 4) == 0);   /* CSW signature */
    CHECK(mock_bulk_in[36 + 12] == 0);              /* CSW status = OK */

    /* U2: WRITE10 of one UF2 block lands the payload in flash. */
    bl_app_erase(hal_memmap());
    bl_image_begin(&img, page);
    uf2_init(&img);

    uint8_t sec[512]; memset(sec, 0, sizeof sec);
    wr32(sec+0, UF2_MAGIC_START0); wr32(sec+4, UF2_MAGIC_START1);
    wr32(sec+8, 0); wr32(sec+12, base); wr32(sec+16, 256);
    wr32(sec+20, 0); wr32(sec+24, 1); wr32(sec+UF2_BLOCK_SIZE-4, UF2_MAGIC_END);
    uint8_t pl[256]; for (int i=0;i<256;i++){ pl[i]=(uint8_t)(i+3); sec[32+i]=pl[i]; }

    mock_usbd_reset_capture();
    uint8_t w10[10] = { 0x2A,0, 0,0,0,0, 0, 0,1, 0 };   /* WRITE10, LBA 0, 1 block */
    cbw(c, 0x22, 512, 0x00, w10, 10);
    mock_usbd_set_bulk_out(c, 31);
    uf2_msc_task();                 /* CBW(WRITE10) -> expect 512 bytes OUT */
    mock_usbd_set_bulk_out(sec, 512);
    for (int i = 0; i < 8; i++) uf2_msc_task();   /* stream 8x64 = 512 -> program + CSW */
    CHECK(memcmp(&mock_flash[base], pl, 256) == 0);
    CHECK(uf2_complete());
    CHECK(memcmp(mock_bulk_in, "USBS", 4) == 0);   /* CSW emitted */
    CHECK(mock_bulk_in[12] == 0);                  /* status OK */

    (void)wr32be;
    if (g_fails == 0) printf("ALL TESTS PASSED: %d checks, 0 failures\n", g_tests);
    else { printf("FAILED: %d/%d\n", g_fails, g_tests); return 1; }
    return 0;
}

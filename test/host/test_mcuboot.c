/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file test_mcuboot.c
 * \brief Host tests for MCUboot image verification + the bundled SHA-256.
 *
 * Builds a valid MCUboot image in mock_flash at app_base (header + payload +
 * TLV info + SHA-256 TLV), and checks the verify decision under corruption,
 * bad magic and a missing SHA TLV. Also checks the SHA-256 of "abc" against the
 * FIPS 180-4 known-answer vector to prove the hash itself is correct.
 */
#include "mcuboot.h"
#include "hal.h"
#include <stdio.h>
#include <string.h>

extern uint8_t mock_flash[];
static int g_tests, g_fails;
#define CHECK(c) do { g_tests++; if(!(c)){g_fails++; printf("  FAIL %s:%d %s\n",__FILE__,__LINE__,#c);} } while(0)

static void wr16(uint8_t *p, uint16_t v){ p[0]=(uint8_t)v; p[1]=(uint8_t)(v>>8); }
static void wr32(uint8_t *p, uint32_t v){ p[0]=(uint8_t)v; p[1]=(uint8_t)(v>>8); p[2]=(uint8_t)(v>>16); p[3]=(uint8_t)(v>>24); }

/*
 * Minimal SHA-256 over a contiguous host buffer, mirroring the library's
 * algorithm, so the test computes the expected TLV digest independently.
 */
static const uint32_t KK[64] = {
    0x428a2f98u,0x71374491u,0xb5c0fbcfu,0xe9b5dba5u,0x3956c25bu,0x59f111f1u,
    0x923f82a4u,0xab1c5ed5u,0xd807aa98u,0x12835b01u,0x243185beu,0x550c7dc3u,
    0x72be5d74u,0x80deb1feu,0x9bdc06a7u,0xc19bf174u,0xe49b69c1u,0xefbe4786u,
    0x0fc19dc6u,0x240ca1ccu,0x2de92c6fu,0x4a7484aau,0x5cb0a9dcu,0x76f988dau,
    0x983e5152u,0xa831c66du,0xb00327c8u,0xbf597fc7u,0xc6e00bf3u,0xd5a79147u,
    0x06ca6351u,0x14292967u,0x27b70a85u,0x2e1b2138u,0x4d2c6dfcu,0x53380d13u,
    0x650a7354u,0x766a0abbu,0x81c2c92eu,0x92722c85u,0xa2bfe8a1u,0xa81a664bu,
    0xc24b8b70u,0xc76c51a3u,0xd192e819u,0xd6990624u,0xf40e3585u,0x106aa070u,
    0x19a4c116u,0x1e376c08u,0x2748774cu,0x34b0bcb5u,0x391c0cb3u,0x4ed8aa4au,
    0x5b9cca4fu,0x682e6ff3u,0x748f82eeu,0x78a5636fu,0x84c87814u,0x8cc70208u,
    0x90befffau,0xa4506cebu,0xbef9a3f7u,0xc67178f2u,
};
#define R(x,n) (((x)>>(n))|((x)<<(32-(n))))

static void sha256(const uint8_t *msg, size_t len, uint8_t out[32])
{
    uint32_t h[8] = {0x6a09e667u,0xbb67ae85u,0x3c6ef372u,0xa54ff53au,
                     0x510e527fu,0x9b05688cu,0x1f83d9abu,0x5be0cd19u};
    size_t total = ((len + 8) / 64 + 1) * 64;      /* padded length */
    static uint8_t buf[4096];
    memset(buf, 0, total);
    memcpy(buf, msg, len);
    buf[len] = 0x80;
    uint64_t bits = (uint64_t)len * 8;
    for (int i = 0; i < 8; i++) buf[total - 1 - i] = (uint8_t)(bits >> (i*8));
    for (size_t off = 0; off < total; off += 64) {
        uint32_t w[64];
        for (int i = 0; i < 16; i++)
            w[i] = (uint32_t)buf[off+i*4]<<24 | (uint32_t)buf[off+i*4+1]<<16 |
                   (uint32_t)buf[off+i*4+2]<<8 | (uint32_t)buf[off+i*4+3];
        for (int i = 16; i < 64; i++) {
            uint32_t s0 = R(w[i-15],7)^R(w[i-15],18)^(w[i-15]>>3);
            uint32_t s1 = R(w[i-2],17)^R(w[i-2],19)^(w[i-2]>>10);
            w[i] = w[i-16]+s0+w[i-7]+s1;
        }
        uint32_t a=h[0],b=h[1],c=h[2],d=h[3],e=h[4],f=h[5],g=h[6],hh=h[7];
        for (int i = 0; i < 64; i++) {
            uint32_t S1=R(e,6)^R(e,11)^R(e,25), ch=(e&f)^(~e&g);
            uint32_t t1=hh+S1+ch+KK[i]+w[i];
            uint32_t S0=R(a,2)^R(a,13)^R(a,22), mj=(a&b)^(a&c)^(b&c);
            uint32_t t2=S0+mj;
            hh=g; g=f; f=e; e=d+t1; d=c; c=b; b=a; a=t1+t2;
        }
        h[0]+=a; h[1]+=b; h[2]+=c; h[3]+=d; h[4]+=e; h[5]+=f; h[6]+=g; h[7]+=hh;
    }
    for (int i = 0; i < 8; i++) {
        out[i*4]=(uint8_t)(h[i]>>24); out[i*4+1]=(uint8_t)(h[i]>>16);
        out[i*4+2]=(uint8_t)(h[i]>>8); out[i*4+3]=(uint8_t)h[i];
    }
}

/*
 * Build a valid MCUboot image at flash offset `base`.
 * Layout: header(32) | payload(img_size) | tlv_info(4) | sha256 tlv(4+32).
 * Returns the total image length written.
 */
static uint32_t build_image(bl_addr_t base, const uint8_t *payload, uint32_t img_size,
                            bool with_sha)
{
    uint8_t *s = &mock_flash[base];
    memset(s, 0, MCUBOOT_HEADER_SIZE);
    wr32(s+0, MCUBOOT_IMAGE_MAGIC);        /* ih_magic    */
    wr32(s+4, 0);                          /* ih_load_addr */
    wr16(s+8, MCUBOOT_HEADER_SIZE);        /* ih_hdr_size */
    wr16(s+10, 0);                         /* ih_protect_tlv_size */
    wr32(s+12, img_size);                  /* ih_img_size */
    wr32(s+16, 0);                         /* ih_flags    */
    s[20]=1; s[21]=2; wr16(s+22, 3); wr32(s+24, 4);  /* ih_ver 1.2.3+4 */

    memcpy(s + MCUBOOT_HEADER_SIZE, payload, img_size);

    uint32_t hashed = MCUBOOT_HEADER_SIZE + img_size;
    uint8_t *tlv = s + hashed;
    uint16_t tlv_tot = with_sha ? (uint16_t)(4 + 4 + 32) : (uint16_t)4;
    wr16(tlv+0, MCUBOOT_TLV_INFO_MAGIC);   /* it_magic   */
    wr16(tlv+2, tlv_tot);                  /* it_tlv_tot */
    if (with_sha) {
        tlv[4]=MCUBOOT_TLV_SHA256; tlv[5]=0; wr16(tlv+6, 32);   /* it_type/it_len */
        uint8_t dg[32];
        sha256(s, hashed, dg);             /* digest over header||image */
        memcpy(tlv+8, dg, 32);
    }
    return hashed + tlv_tot;
}

int main(void)
{
    bl_addr_t base = hal_memmap()->app_base;
    uint32_t  slot = hal_memmap()->flash_size - base;
    bl_addr_t entry = 0;
    mcuboot_version_t ver;

    /* S0: SHA-256 known-answer — hash of "abc" (FIPS 180-4). */
    uint8_t dg[32];
    static const uint8_t abc[32] = {
        0xba,0x78,0x16,0xbf,0x8f,0x01,0xcf,0xea,0x41,0x41,0x40,0xde,0x5d,0xae,0x22,0x23,
        0xb0,0x03,0x61,0xa3,0x96,0x17,0x7a,0x9c,0xb4,0x10,0xff,0x61,0xf2,0x00,0x15,0xad};
    sha256((const uint8_t*)"abc", 3, dg);
    CHECK(memcmp(dg, abc, 32) == 0);

    uint8_t payload[200];
    for (int i = 0; i < 200; i++) payload[i] = (uint8_t)(0xA5 ^ i);

    /* V1: a valid image verifies, exposes entry and version. */
    memset(mock_flash, 0xFF, 0x4000);
    build_image(base, payload, sizeof payload, true);
    CHECK(mcuboot_verify(base, slot, &entry, &ver) == BL_OK);
    CHECK(entry == base + MCUBOOT_HEADER_SIZE);
    CHECK(ver.major == 1 && ver.minor == 2 && ver.revision == 3 && ver.build_num == 4);

    /* V2: NULL out-params are accepted. */
    CHECK(mcuboot_verify(base, slot, NULL, NULL) == BL_OK);

    /* V3: corrupting one payload byte breaks the hash. */
    mock_flash[base + MCUBOOT_HEADER_SIZE + 10] ^= 0x01;
    CHECK(mcuboot_verify(base, slot, NULL, NULL) == BL_ERR);
    mock_flash[base + MCUBOOT_HEADER_SIZE + 10] ^= 0x01;          /* restore */
    CHECK(mcuboot_verify(base, slot, NULL, NULL) == BL_OK);

    /* V4: a bad header magic is rejected. */
    mock_flash[base] ^= 0xFF;
    CHECK(mcuboot_verify(base, slot, NULL, NULL) == BL_ERR);

    /* V5: a well-formed image whose TLV area carries no SHA-256 is rejected. */
    memset(mock_flash, 0xFF, 0x4000);
    build_image(base, payload, sizeof payload, false);
    CHECK(mcuboot_verify(base, slot, NULL, NULL) == BL_ERR);

    /* V6: a slot too small for even a header is rejected. */
    CHECK(mcuboot_verify(base, 8, NULL, NULL) == BL_ERR);

    if (g_fails == 0) printf("ALL TESTS PASSED: %d checks, 0 failures\n", g_tests);
    else { printf("FAILED: %d/%d\n", g_fails, g_tests); return 1; }
    return 0;
}

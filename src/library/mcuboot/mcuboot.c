/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file mcuboot.c
 * \brief MCUboot image verification + a compact, self-contained SHA-256.
 *
 * The SHA-256 below is a small public-domain-style implementation (FIPS 180-4),
 * kept static to this translation unit so the library has no external crypto
 * dependency and performs no dynamic allocation. The image is fed to the hash
 * by streaming flash in small blocks through hal_flash_read().
 */
#include "mcuboot.h"
#include "hal.h"
#include <string.h>

/* ------------------------------------------------------------------------- */
/* SHA-256 (FIPS 180-4), incremental, no tables beyond the round constants.   */
/* ------------------------------------------------------------------------- */

typedef struct {
    uint32_t state[8];   /* running hash                       */
    uint64_t bitlen;     /* total message length in bits       */
    uint8_t  buf[64];    /* partial 512-bit block              */
    uint32_t fill;       /* bytes currently in buf             */
} sha256_t;

static const uint32_t k_sha256_k[64] = {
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

#define ROR(x, n)  (((x) >> (n)) | ((x) << (32 - (n))))

static void sha256_init(sha256_t *c)
{
    static const uint32_t iv[8] = {
        0x6a09e667u,0xbb67ae85u,0x3c6ef372u,0xa54ff53au,
        0x510e527fu,0x9b05688cu,0x1f83d9abu,0x5be0cd19u,
    };
    memcpy(c->state, iv, sizeof iv);
    c->bitlen = 0;
    c->fill   = 0;
}

static void sha256_block(sha256_t *c, const uint8_t *p)
{
    uint32_t w[64];
    for (int i = 0; i < 16; i++)
        w[i] = (uint32_t)p[i*4] << 24 | (uint32_t)p[i*4+1] << 16 |
               (uint32_t)p[i*4+2] << 8 | (uint32_t)p[i*4+3];
    for (int i = 16; i < 64; i++) {
        uint32_t s0 = ROR(w[i-15], 7) ^ ROR(w[i-15], 18) ^ (w[i-15] >> 3);
        uint32_t s1 = ROR(w[i-2], 17) ^ ROR(w[i-2], 19) ^ (w[i-2] >> 10);
        w[i] = w[i-16] + s0 + w[i-7] + s1;
    }
    uint32_t a = c->state[0], b = c->state[1], cc = c->state[2], d = c->state[3];
    uint32_t e = c->state[4], f = c->state[5], g = c->state[6], h = c->state[7];
    for (int i = 0; i < 64; i++) {
        uint32_t S1 = ROR(e, 6) ^ ROR(e, 11) ^ ROR(e, 25);
        uint32_t ch = (e & f) ^ (~e & g);
        uint32_t t1 = h + S1 + ch + k_sha256_k[i] + w[i];
        uint32_t S0 = ROR(a, 2) ^ ROR(a, 13) ^ ROR(a, 22);
        uint32_t maj = (a & b) ^ (a & cc) ^ (b & cc);
        uint32_t t2 = S0 + maj;
        h = g; g = f; f = e; e = d + t1; d = cc; cc = b; b = a; a = t1 + t2;
    }
    c->state[0] += a; c->state[1] += b; c->state[2] += cc; c->state[3] += d;
    c->state[4] += e; c->state[5] += f; c->state[6] += g; c->state[7] += h;
}

static void sha256_update(sha256_t *c, const uint8_t *data, uint32_t len)
{
    c->bitlen += (uint64_t)len * 8;
    while (len) {
        uint32_t n = 64 - c->fill;
        if (n > len) n = len;
        memcpy(c->buf + c->fill, data, n);
        c->fill += n; data += n; len -= n;
        if (c->fill == 64) { sha256_block(c, c->buf); c->fill = 0; }
    }
}

static void sha256_final(sha256_t *c, uint8_t out[32])
{
    uint64_t bits = c->bitlen;
    uint8_t pad = 0x80;
    sha256_update(c, &pad, 1);          /* note: bumps bitlen, harmless here */
    static const uint8_t zero[64] = {0};
    /* pad with zeros until 56 mod 64 */
    while (c->fill != 56) sha256_update(c, zero, 1);
    uint8_t lenb[8];
    for (int i = 0; i < 8; i++) lenb[i] = (uint8_t)(bits >> (56 - i*8));
    /* feed length manually so bitlen accounting stays correct */
    memcpy(c->buf + c->fill, lenb, 8);
    sha256_block(c, c->buf);
    c->fill = 0;
    for (int i = 0; i < 8; i++) {
        out[i*4]   = (uint8_t)(c->state[i] >> 24);
        out[i*4+1] = (uint8_t)(c->state[i] >> 16);
        out[i*4+2] = (uint8_t)(c->state[i] >> 8);
        out[i*4+3] = (uint8_t)(c->state[i]);
    }
}

/* ------------------------------------------------------------------------- */
/* Little-endian readers over a byte buffer (host-endian independent).        */
/* ------------------------------------------------------------------------- */

static uint16_t rd16(const uint8_t *p) { return (uint16_t)(p[0] | (uint16_t)p[1] << 8); }
static uint32_t rd32(const uint8_t *p)
{ return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }

/* Hash [base, base+len) by streaming flash in small blocks (no big buffer). */
static bl_status_t hash_region(bl_addr_t base, uint32_t len, uint8_t out[32])
{
    sha256_t sh;
    uint8_t  blk[64];
    sha256_init(&sh);
    while (len) {
        uint32_t n = len < sizeof blk ? len : (uint32_t)sizeof blk;
        if (hal_flash_read(base, blk, n) != BL_OK) return BL_ERR;
        sha256_update(&sh, blk, n);
        base += n; len -= n;
    }
    sha256_final(&sh, out);
    return BL_OK;
}

/* ------------------------------------------------------------------------- */
/* MCUboot image verification.                                                */
/* ------------------------------------------------------------------------- */

bl_status_t mcuboot_verify(bl_addr_t base, uint32_t slot_len,
                           bl_addr_t *entry, mcuboot_version_t *ver)
{
    uint8_t hdr[MCUBOOT_HEADER_SIZE];

    if (slot_len < MCUBOOT_HEADER_SIZE) return BL_ERR;
    if (hal_flash_read(base, hdr, MCUBOOT_HEADER_SIZE) != BL_OK) return BL_ERR;

    if (rd32(hdr + 0) != MCUBOOT_IMAGE_MAGIC) return BL_ERR;     /* ih_magic   */

    uint16_t hdr_size    = rd16(hdr + 8);                        /* ih_hdr_size */
    uint16_t prot_tlv    = rd16(hdr + 10);                       /* ih_protect_tlv_size */
    uint32_t img_size    = rd32(hdr + 12);                       /* ih_img_size */

    /* Region covered by the digest: header || image || protected TLVs. */
    uint64_t hashed = (uint64_t)hdr_size + img_size + prot_tlv;
    if (hdr_size < MCUBOOT_HEADER_SIZE || hashed > slot_len) return BL_ERR;

    /* TLV info header sits right after the hashed region. */
    bl_addr_t tlv_off = base + (uint32_t)hashed;
    if ((uint64_t)hashed + 4 > slot_len) return BL_ERR;

    uint8_t info[4];
    if (hal_flash_read(tlv_off, info, sizeof info) != BL_OK) return BL_ERR;
    if (rd16(info + 0) != MCUBOOT_TLV_INFO_MAGIC) return BL_ERR; /* it_magic   */
    uint16_t tlv_tot = rd16(info + 2);                           /* it_tlv_tot (incl. these 4 bytes) */
    if (tlv_tot < 4 || (uint64_t)hashed + tlv_tot > slot_len) return BL_ERR;

    /* Walk the TLV entries looking for the SHA-256 digest. */
    uint8_t tlv_sha[MCUBOOT_SHA256_LEN];
    bool    have_sha = false;
    uint32_t pos = 4;                                            /* offset within TLV area */
    while (pos + 4 <= tlv_tot) {
        uint8_t t[4];
        if (hal_flash_read(tlv_off + pos, t, sizeof t) != BL_OK) return BL_ERR;
        uint8_t  type = t[0];                                    /* it_type        */
        uint16_t tlen = rd16(t + 2);                             /* it_len         */
        pos += 4;
        if ((uint64_t)pos + tlen > tlv_tot) return BL_ERR;
        if (type == MCUBOOT_TLV_SHA256) {
            if (tlen != MCUBOOT_SHA256_LEN) return BL_ERR;
            if (hal_flash_read(tlv_off + pos, tlv_sha, tlen) != BL_OK) return BL_ERR;
            have_sha = true;
            break;
        }
        pos += tlen;
    }
    if (!have_sha) return BL_ERR;

    /* Recompute and compare. */
    uint8_t calc[MCUBOOT_SHA256_LEN];
    if (hash_region(base, (uint32_t)hashed, calc) != BL_OK) return BL_ERR;
    if (memcmp(calc, tlv_sha, MCUBOOT_SHA256_LEN) != 0) return BL_ERR;

    if (ver) {
        ver->major     = hdr[20];                               /* ih_ver.iv_major     */
        ver->minor     = hdr[21];                               /* ih_ver.iv_minor     */
        ver->revision  = rd16(hdr + 22);                        /* ih_ver.iv_revision  */
        ver->build_num = rd32(hdr + 24);                        /* ih_ver.iv_build_num */
    }
    if (entry) *entry = base + hdr_size;                        /* XIP application start */
    return BL_OK;
}

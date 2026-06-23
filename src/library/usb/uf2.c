/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file uf2.c
 * \brief UF2 block parser + payload programming. (The MSC/SCSI bulk-only transport
 *        that delivers the 512-byte sectors lives in uf2_msc.c.)
 */
#include "uf2.h"
#include <string.h>

static bl_image_t *s_img;
static uint32_t    s_received;     /* count of flash blocks programmed         */
static uint32_t    s_num_blocks;   /* total expected (from the first block)    */

static uint32_t rd32(const uint8_t *p)
{ return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24); }

bool uf2_parse(const uint8_t *s, uf2_block_t *o)
{
    if (rd32(s) != UF2_MAGIC_START0 || rd32(s + 4) != UF2_MAGIC_START1) return false;
    if (rd32(s + UF2_BLOCK_SIZE - 4) != UF2_MAGIC_END) return false;
    o->flags        = rd32(s + 8);
    o->target_addr  = rd32(s + 12);
    o->payload_size = rd32(s + 16);
    o->block_no     = rd32(s + 20);
    o->num_blocks   = rd32(s + 24);
    o->data         = s + 32;
    if (o->payload_size > 476u) return false;     /* UF2 max payload */
    return true;
}

void uf2_init(bl_image_t *img)
{
    s_img = img; s_received = 0; s_num_blocks = 0;
}

bl_status_t uf2_program(const uf2_block_t *b)
{
    if (s_num_blocks == 0) s_num_blocks = b->num_blocks;
    if (b->flags & UF2_FLAG_NOFLASH) { s_received++; return BL_OK; }  /* metadata only */

    bl_status_t r = bl_image_seek(s_img, b->target_addr);
    if (r == BL_OK) r = bl_image_write(s_img, b->data, (uint32_t)b->payload_size);
    if (r == BL_OK) {
        s_received++;
        if (s_received >= s_num_blocks) bl_image_end(s_img);   /* finalize last page */
    }
    return r;
}

bool uf2_complete(void)
{
    return s_num_blocks != 0 && s_received >= s_num_blocks;
}

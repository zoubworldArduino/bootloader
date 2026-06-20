/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file blhex.c
 * \brief blhex protocol engine: parse Intel-HEX (+ ext records) lines and drive
 *        the image manager / HAL. ACK '.' on success, NAK '!' on error.
 */
#include "blhex.h"
#include "hal.h"

static void emit_str(blhex_t *b, const char *p) { while (*p) b->emit((uint8_t)*p++); }

static void emit_hex32(blhex_t *b, uint32_t v)
{
    static const char hx[] = "0123456789ABCDEF";
    for (int i = 28; i >= 0; i -= 4) b->emit((uint8_t)hx[(v >> i) & 0xF]);
}

static uint32_t be32(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8)  |  (uint32_t)p[3];
}

static void ack(blhex_t *b, bl_status_t st)
{
    b->emit(st == BL_OK ? '.' : '!');
    emit_str(b, "\r\n");
}

static void identify(blhex_t *b)
{
    const hal_memmap_t *mm = hal_memmap();
    emit_str(b, "BLHEX flash=");  emit_hex32(b, mm->flash_size);
    emit_str(b, " page=");        emit_hex32(b, mm->page_size);
    emit_str(b, " erase=");       emit_hex32(b, mm->erase_size);
    emit_str(b, " app=");         emit_hex32(b, mm->app_base);
    emit_str(b, "\r\n");
}

static bl_status_t process(blhex_t *b)
{
    ihex_record_t rec;
    bl_status_t st = ihex_parse_line(&b->hp, b->line, &rec);
    if (st != BL_OK) return st;

    switch ((unsigned)rec.type) {
    case IHEX_DATA:
        if (rec.addr != b->img->cursor) {
            st = bl_image_seek(b->img, rec.addr);
            if (st != BL_OK) return st;
        }
        return bl_image_write(b->img, rec.data, rec.len);

    case IHEX_EXT_LIN_ADDR:                  /* base already applied by parser */
        return BL_OK;

    case IHEX_EOF:
        st = bl_image_end(b->img);
        if (st == BL_OK && b->have_crc)
            st = bl_image_verify(b->img, b->expect_crc);
        return st;

    case BLHEX_REC_IDENTIFY:
        identify(b);
        return BL_OK;

    case BLHEX_REC_ERASE:
        if (rec.len < 8) return BL_ERR_PARAM;
        return hal_flash_erase(be32(&rec.data[0]), be32(&rec.data[4]));

    case BLHEX_REC_IMAGE_CRC:
        if (rec.len < 4) return BL_ERR_PARAM;
        b->expect_crc = be32(&rec.data[0]);
        b->have_crc = true;
        return BL_OK;

    case BLHEX_REC_GO: {
        uint32_t addr = (rec.len >= 4) ? be32(&rec.data[0]) : hal_memmap()->app_base;
        bl_image_end(b->img);
        hal_jump_to_app(addr);              /* no return on hardware */
        return BL_OK;
    }
    default:
        return BL_ERR_UNSUPPORTED;
    }
}

void blhex_init(blhex_t *b, blhex_emit_fn emit, bl_image_t *img)
{
    b->emit = emit; b->img = img;
    ihex_init(&b->hp);
    b->expect_crc = 0; b->have_crc = false; b->pos = 0;
}

bl_status_t blhex_feed(blhex_t *b, uint8_t byte)
{
    if (byte == '\n' || byte == '\r') {
        if (b->pos) {
            b->line[b->pos] = '\0';
            if (b->line[0] == ':') ack(b, process(b));
            b->pos = 0;
        }
        return BL_OK;
    }
    if (b->pos < sizeof(b->line) - 1) b->line[b->pos++] = (char)byte;
    return BL_OK;
}

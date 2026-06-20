/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file bl_protocol.c
 * \brief Image manager: sequential page-buffered programming onto hal_flash_*,
 *        plus whole-region erase and CRC-32 verify. Layer B, MCU-agnostic.
 */
#include "bl_protocol.h"
#include "crc.h"

static bool in_app(const hal_memmap_t *mm, bl_addr_t a)
{
    return a >= mm->app_base && a < (mm->flash_base + mm->flash_size);
}

static bl_status_t flush_page(bl_image_t *img)
{
    uint32_t ps = img->mm->page_size;
    uint32_t used = img->page_fill;
    if (!used) return BL_OK;
    for (uint32_t i = used; i < ps; i++) img->page_buf[i] = 0xFF;   /* pad */
    bl_status_t st = hal_flash_write(img->cursor - used, img->page_buf, ps);
    img->page_fill = 0;
    return st;
}

bl_status_t bl_image_begin(bl_image_t *img, uint8_t *page_buf)
{
    img->mm = hal_memmap();
    img->page_buf = page_buf;
    img->cursor = img->mm->app_base;
    img->lo = 0xFFFFFFFFu;
    img->hi = 0;
    img->page_fill = 0;
    return BL_OK;
}

bl_status_t bl_image_seek(bl_image_t *img, bl_addr_t addr)
{
    if (!in_app(img->mm, addr)) return BL_ERR_RANGE;
    bl_status_t st = flush_page(img);       /* finish the current page first */
    if (st != BL_OK) return st;
    img->cursor = addr;
    return BL_OK;
}

bl_status_t bl_image_write(bl_image_t *img, const uint8_t *data, uint32_t len)
{
    uint32_t ps = img->mm->page_size;
    while (len--) {
        if (!in_app(img->mm, img->cursor)) return BL_ERR_RANGE;
        img->page_buf[img->page_fill++] = *data++;
        if (img->cursor < img->lo) img->lo = img->cursor;
        if (img->cursor + 1 > img->hi) img->hi = img->cursor + 1;
        img->cursor++;
        if (img->page_fill == ps) {
            bl_status_t st = flush_page(img);
            if (st != BL_OK) return st;
        }
    }
    return BL_OK;
}

bl_status_t bl_image_end(bl_image_t *img) { return flush_page(img); }

bl_status_t bl_image_verify(bl_image_t *img, uint32_t expect_crc32)
{
    if (img->hi <= img->lo) return BL_ERR_VERIFY;
    uint32_t crc = 0xFFFFFFFFu;
    uint8_t b;
    for (bl_addr_t a = img->lo; a < img->hi; a++) {
        if (hal_flash_read(a, &b, 1) != BL_OK) return BL_ERR;
        crc = crc32_ieee_update(crc, b);
    }
    return (crc32_ieee_final(crc) == expect_crc32) ? BL_OK : BL_ERR_VERIFY;
}

bl_status_t bl_app_erase(const hal_memmap_t *mm)
{
    return hal_flash_erase(mm->app_base,
                           (mm->flash_base + mm->flash_size) - mm->app_base);
}

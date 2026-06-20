/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file bl_protocol.h
 * \brief Protocol layer (B) — abstract, transport- and MCU-agnostic primitives.
 *
 * Reusable building blocks shared by the protocol libraries (src/library) and
 * the application personalities (src/app): the image manager (address mapping +
 * page buffering onto hal_flash_*), integrity helpers, and a session context.
 * Concrete wire protocols (stk500, samba, xmodem, dfu, ...) live in src/library/
 * and use these primitives.
 */
#ifndef BL_PROTOCOL_H
#define BL_PROTOCOL_H

#include "bl_types.h"
#include "hal.h"

/** Image-programming session: buffers writes into flash pages and tracks range. */
typedef struct {
    const hal_memmap_t *mm;        /**< Target memory map.                    */
    bl_addr_t cursor;              /**< Next write address.                   */
    bl_addr_t lo, hi;             /**< Written range (for verify).           */
    uint32_t  page_fill;           /**< Bytes buffered in the current page.   */
    uint8_t  *page_buf;            /**< Page-sized staging buffer (caller).   */
} bl_image_t;

/** Start an image session; \p page_buf must be >= mm->page_size bytes. */
bl_status_t bl_image_begin(bl_image_t *img, uint8_t *page_buf);
/** Set the write cursor (address must be inside the app region). */
bl_status_t bl_image_seek (bl_image_t *img, bl_addr_t addr);
/** Append data at the cursor (buffers, flushes full pages to flash). */
bl_status_t bl_image_write(bl_image_t *img, const uint8_t *data, uint32_t len);
/** Flush any partial page and finalize. */
bl_status_t bl_image_end  (bl_image_t *img);
/** Verify the written range against an expected CRC-32. */
bl_status_t bl_image_verify(bl_image_t *img, uint32_t expect_crc32);

/** Erase the whole application region (before programming). */
bl_status_t bl_app_erase(const hal_memmap_t *mm);

#endif /* BL_PROTOCOL_H */

/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file blhex.h
 * \brief Our own protocol (directive #30, Q6): Intel-HEX base + extension records.
 *
 * Line-oriented ASCII, terminated by newline. Standard Intel-HEX records work as-is
 * (data/EOF/ext-linear-addr) so plain .hex files upload; extension record types in
 * the user range add identify/erase/image-CRC/go. Builds on hexparse + crc + the
 * image manager. One engine per active transport → multiple protocols on multiple
 * pins simultaneously (Q8).
 */
#ifndef LIB_BLHEX_H
#define LIB_BLHEX_H

#include "bl_types.h"
#include "bl_protocol.h"
#include "hexparse.h"

/* Extension record types (Intel-HEX type byte, user range 0xA0..). */
#define BLHEX_REC_IDENTIFY   0xA0   /**< host asks; device replies info line   */
#define BLHEX_REC_ERASE      0xA1   /**< payload: addr[4] len[4] (big-endian)  */
#define BLHEX_REC_IMAGE_CRC  0xA2   /**< payload: crc32[4] (expected, BE)      */
#define BLHEX_REC_GO         0xA3   /**< payload: addr[4] (BE) or empty=app    */

/** Byte sink for replies (ACK '.', NAK '!', identify line). */
typedef bl_status_t (*blhex_emit_fn)(uint8_t byte);

typedef struct {
    blhex_emit_fn emit;
    bl_image_t   *img;
    ihex_parser_t hp;
    uint32_t      expect_crc;
    bool          have_crc;
    char          line[80];
    uint8_t       pos;
} blhex_t;

void        blhex_init(blhex_t *b, blhex_emit_fn emit, bl_image_t *img);
/** Feed one received byte; a complete '\n'-terminated line is parsed and acted on. */
bl_status_t blhex_feed(blhex_t *b, uint8_t byte);

#endif /* LIB_BLHEX_H */

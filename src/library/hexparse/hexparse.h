/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file hexparse.h
 * \brief Intel HEX record parser (protocol library).
 *
 * Stream-oriented: feed one text line, get a decoded record. Personalities that
 * accept Intel-HEX over a byte transport (e.g. some arduino/stk500 flows) use
 * this to turn records into (address,data) writes for the image manager.
 */
#ifndef LIB_HEXPARSE_H
#define LIB_HEXPARSE_H

#include "bl_types.h"

/** Intel HEX record types. */
typedef enum {
    IHEX_DATA            = 0x00,
    IHEX_EOF             = 0x01,
    IHEX_EXT_SEG_ADDR    = 0x02,
    IHEX_START_SEG_ADDR  = 0x03,
    IHEX_EXT_LIN_ADDR    = 0x04,
    IHEX_START_LIN_ADDR  = 0x05,
} ihex_type_t;

/** One decoded record (data points into the caller's line buffer). */
typedef struct {
    ihex_type_t type;
    uint32_t    addr;      /**< Full 32-bit address (with extended base).   */
    uint8_t     len;       /**< Data byte count.                            */
    const uint8_t *data;   /**< Decoded payload.                            */
} ihex_record_t;

/** Running parser state (tracks the extended-address base). */
typedef struct {
    uint32_t base;         /**< Upper address bits from ext-addr records.   */
    uint8_t  buf[32];      /**< Decode scratch for the current record.      */
} ihex_parser_t;

void        ihex_init(ihex_parser_t *p);
/** Parse one ':'-prefixed ASCII line; fills \p rec. BL_ERR_CRC on checksum. */
bl_status_t ihex_parse_line(ihex_parser_t *p, const char *line,
                            ihex_record_t *rec);

#endif /* LIB_HEXPARSE_H */

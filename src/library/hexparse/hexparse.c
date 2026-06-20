/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file hexparse.c
 * \brief Intel HEX line parser. Decodes ":LLAAAATT[DD..]CC", validates the
 *        checksum, tracks the extended-linear base, and reports the record.
 *        Any record type byte is accepted (ext types are passed through for blhex).
 */
#include "hexparse.h"

static int hexnyb(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

/* Read 2 hex chars as a byte; advance *pp; -1 on error. */
static int hexbyte(const char **pp)
{
    int hi = hexnyb((*pp)[0]); if (hi < 0) return -1;
    int lo = hexnyb((*pp)[1]); if (lo < 0) return -1;
    *pp += 2;
    return (hi << 4) | lo;
}

void ihex_init(ihex_parser_t *p) { p->base = 0; }

bl_status_t ihex_parse_line(ihex_parser_t *p, const char *line, ihex_record_t *rec)
{
    if (*line != ':') return BL_ERR_PARAM;
    const char *q = line + 1;

    int ll = hexbyte(&q);  if (ll < 0 || ll > (int)sizeof(p->buf)) return BL_ERR_PARAM;
    int ah = hexbyte(&q);  if (ah < 0) return BL_ERR_PARAM;
    int al = hexbyte(&q);  if (al < 0) return BL_ERR_PARAM;
    int tt = hexbyte(&q);  if (tt < 0) return BL_ERR_PARAM;

    uint8_t sum = (uint8_t)(ll + ah + al + tt);
    for (int i = 0; i < ll; i++) {
        int b = hexbyte(&q); if (b < 0) return BL_ERR_PARAM;
        p->buf[i] = (uint8_t)b;
        sum = (uint8_t)(sum + b);
    }
    int cc = hexbyte(&q); if (cc < 0) return BL_ERR_PARAM;
    if ((uint8_t)(sum + cc) != 0) return BL_ERR_CRC;     /* checksum mismatch */

    uint16_t off = (uint16_t)((ah << 8) | al);
    rec->type = (ihex_type_t)tt;
    rec->len  = (uint8_t)ll;
    rec->data = p->buf;

    if (tt == IHEX_EXT_LIN_ADDR && ll >= 2)
        p->base = ((uint32_t)p->buf[0] << 24) | ((uint32_t)p->buf[1] << 16);

    rec->addr = p->base + off;
    return BL_OK;
}

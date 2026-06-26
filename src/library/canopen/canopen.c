/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file canopen.c
 * \brief CANopen SDO download server engine: parse Initiate/Segment download
 *        requests on 0x600+id, route the program payload to the image manager,
 *        and reply with the 0x580+id ack/abort frames. Layer B, MCU-agnostic.
 */
#include "canopen.h"

/* --- SDO command specifiers (top 3 bits of byte 0) ------------------------ */
#define CCS_DOWNLOAD_SEGMENT   0u   /**< client -> server: download segment    */
#define CCS_INITIATE_DOWNLOAD  1u   /**< client -> server: initiate download   */
#define SCS_DOWNLOAD_SEGMENT   1u   /**< server -> client: segment ack (0x20)  */
#define SCS_INITIATE_DOWNLOAD  3u   /**< server -> client: initiate ack (0x60) */
#define CS_ABORT            0x80u   /**< abort transfer                        */

/* --- SDO abort codes (CiA 301, little-endian on the wire) ----------------- */
#define ABORT_TOGGLE       0x05030000u  /**< toggle bit not alternated         */
#define ABORT_CS_INVALID   0x05040001u  /**< command specifier not valid       */
#define ABORT_NO_OBJECT    0x06020000u  /**< object does not exist             */
#define ABORT_NO_SUBINDEX  0x06090011u  /**< sub-index does not exist          */
#define ABORT_HW_ERROR     0x06060000u  /**< access failed (hardware error)    */
#define ABORT_GENERAL      0x08000000u  /**< general error                     */

static uint32_t le32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static void put_le32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v;        p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24);
}

/* Start a response frame (8 bytes, zeroed) addressed to the SDO tx COB-id. */
static void resp_begin(const canopen_t *co, canopen_frame_t *r)
{
    r->id = (uint16_t)CANOPEN_SDO_TX(co->node_id);
    r->len = 8;
    for (int i = 0; i < 8; i++) r->data[i] = 0;
}

/* Build an SDO abort response for the given multiplexer + code. */
static bool abort_sdo(canopen_t *co, canopen_frame_t *r,
                      uint16_t index, uint8_t sub, uint32_t code)
{
    resp_begin(co, r);
    r->data[0] = CS_ABORT;
    r->data[1] = (uint8_t)index;
    r->data[2] = (uint8_t)(index >> 8);
    r->data[3] = sub;
    put_le32(&r->data[4], code);
    co->in_download = false;
    return true;
}

/* Write program payload to flash sequentially; map errors to an abort code. */
static bl_status_t store(canopen_t *co, const uint8_t *data, uint32_t len)
{
    bl_status_t st = bl_image_write(co->img, data, len);
    if (st == BL_OK) co->recv_size += len;
    return st;
}

/* --- Initiate Domain Download (ccs = 1) ----------------------------------- */
static bool initiate(canopen_t *co, const canopen_frame_t *req, canopen_frame_t *r)
{
    uint8_t  cmd   = req->data[0];
    uint16_t index = (uint16_t)(req->data[1] | (req->data[2] << 8));
    uint8_t  sub   = req->data[3];
    bool     e     = (cmd >> 1) & 1u;   /* expedited           */
    bool     s     = cmd & 1u;          /* size indicated      */

    if (index == CANOPEN_IDX_PROGRAM_CONTROL) {
        if (sub != CANOPEN_SUB_PROGRAM) return abort_sdo(co, r, index, sub, ABORT_NO_SUBINDEX);
        /* Expedited 1-byte write: value 0x01 = start the application. */
        if (e && (req->data[4] == CANOPEN_PROGRAM_START)) {
            co->jump = true;
            co->done = true;
        }
        resp_begin(co, r);
        r->data[0] = (uint8_t)(SCS_INITIATE_DOWNLOAD << 5);  /* 0x60 */
        r->data[1] = (uint8_t)index; r->data[2] = (uint8_t)(index >> 8); r->data[3] = sub;
        return true;
    }

    if (index != CANOPEN_IDX_PROGRAM_DATA)
        return abort_sdo(co, r, index, sub, ABORT_NO_OBJECT);
    if (sub != CANOPEN_SUB_PROGRAM)
        return abort_sdo(co, r, index, sub, ABORT_NO_SUBINDEX);

    if (e) {
        /* Expedited: 1..4 data bytes carried in bytes 4..7. */
        uint8_t n = s ? ((cmd >> 2) & 3u) : 0u;   /* unused-byte count */
        uint32_t nbytes = 4u - n;
        if (store(co, &req->data[4], nbytes) != BL_OK)
            return abort_sdo(co, r, index, sub, ABORT_HW_ERROR);
        bl_image_end(co->img);                     /* small object: flush now */
        co->done = true;
    } else {
        /* Segmented: optional total size in bytes 4..7; data follows in segments. */
        co->in_download = true;
        co->toggle = false;
        co->expect_size = s ? le32(&req->data[4]) : 0u;
        co->recv_size = 0;
    }
    resp_begin(co, r);
    r->data[0] = (uint8_t)(SCS_INITIATE_DOWNLOAD << 5);      /* 0x60 */
    r->data[1] = (uint8_t)index; r->data[2] = (uint8_t)(index >> 8); r->data[3] = sub;
    return true;
}

/* --- Download Domain Segment (ccs = 0) ------------------------------------ */
static bool segment(canopen_t *co, const canopen_frame_t *req, canopen_frame_t *r)
{
    uint8_t cmd = req->data[0];
    bool    t   = (cmd >> 4) & 1u;       /* toggle              */
    uint8_t n   = (cmd >> 1) & 7u;       /* unused-byte count   */
    bool    c   = cmd & 1u;              /* last segment        */

    if (!co->in_download)
        return abort_sdo(co, r, CANOPEN_IDX_PROGRAM_DATA, CANOPEN_SUB_PROGRAM, ABORT_CS_INVALID);
    if (t != co->toggle)
        return abort_sdo(co, r, CANOPEN_IDX_PROGRAM_DATA, CANOPEN_SUB_PROGRAM, ABORT_TOGGLE);

    uint32_t seg_len = 7u - n;           /* segment data: bytes 1..7 */
    if (store(co, &req->data[1], seg_len) != BL_OK)
        return abort_sdo(co, r, CANOPEN_IDX_PROGRAM_DATA, CANOPEN_SUB_PROGRAM, ABORT_HW_ERROR);

    resp_begin(co, r);
    r->data[0] = (uint8_t)((SCS_DOWNLOAD_SEGMENT << 5) | (t << 4));   /* 0x20|t<<4 */
    co->toggle = !co->toggle;

    if (c) {                              /* end of domain: flush + ready to jump */
        co->in_download = false;
        bl_image_end(co->img);
        co->done = true;
    }
    return true;
}

void canopen_init(canopen_t *co, bl_image_t *img, uint8_t node_id)
{
    co->img = img;
    co->node_id = node_id ? node_id : (uint8_t)CANOPEN_NODE_ID;
    co->in_download = false;
    co->toggle = false;
    co->expect_size = 0;
    co->recv_size = 0;
    co->jump = false;
    co->done = false;
}

bool canopen_feed(canopen_t *co, const canopen_frame_t *req, canopen_frame_t *resp)
{
    /* Only SDO requests addressed to this node are served. */
    if (req->id != (uint16_t)CANOPEN_SDO_RX(co->node_id)) return false;
    if (req->len < 1) return false;

    switch (req->data[0] >> 5) {
    case CCS_INITIATE_DOWNLOAD: return initiate(co, req, resp);
    case CCS_DOWNLOAD_SEGMENT:  return segment(co, req, resp);
    default:
        /* Unsupported client command specifier (e.g. upload) → abort. */
        return abort_sdo(co, resp, 0, 0, ABORT_CS_INVALID);
    }
}

bool canopen_complete(const canopen_t *co) { return co->done; }

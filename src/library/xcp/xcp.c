/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file xcp.c
 * \brief XCP slave engine: parse the standard flash-programming CTOs (CONNECT,
 *        SET_MTA, PROGRAM_START/CLEAR, PROGRAM/PROGRAM_NEXT, PROGRAM_RESET),
 *        route the program payload to the image manager, and reply with positive
 *        (0xFF) or error (0xFE + code) response packets. Layer B, MCU-agnostic.
 *
 * Byte order is Intel/little-endian (as announced in CONNECT's COMM_MODE_BASIC),
 * address granularity is BYTE: one PROGRAM "element" is exactly one byte.
 */
#include "xcp.h"

/* Decode a 32-bit little-endian field (XCP default byte order). */
static uint32_t le32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

/* Build a 1-byte positive response (0xFF). */
static bool ok0(uint8_t *resp, uint8_t *resplen)
{
    resp[0] = XCP_PID_RES;
    *resplen = 1;
    return true;
}

/* Build a 2-byte error response (0xFE + code). */
static bool err(uint8_t *resp, uint8_t *resplen, uint8_t code)
{
    resp[0] = XCP_PID_ERR;
    resp[1] = code;
    *resplen = 2;
    return true;
}

/* --- CONNECT (0xFF): announce resources, comm mode and versions ----------- */
static bool do_connect(xcp_t *x, uint8_t *resp, uint8_t *resplen)
{
    x->connected  = true;
    x->pgm_active = false;
    resp[0] = XCP_PID_RES;
    resp[1] = XCP_RESOURCE_PGM;     /* RESOURCE: programming supported        */
    resp[2] = 0x00;                 /* COMM_MODE_BASIC: Intel order, AG=BYTE   */
    resp[3] = XCP_MAX_CTO;          /* MAX_CTO                                 */
    resp[4] = (uint8_t)XCP_MAX_DTO; /* MAX_DTO (low byte)                      */
    resp[5] = 0x00;                 /* MAX_DTO (high byte)                     */
    resp[6] = 0x01;                 /* XCP protocol layer version              */
    resp[7] = 0x01;                 /* XCP transport layer version             */
    *resplen = 8;
    return true;
}

/* --- GET_STATUS (0xFD): minimal session/protection status ----------------- */
static bool do_get_status(uint8_t *resp, uint8_t *resplen)
{
    resp[0] = XCP_PID_RES;
    resp[1] = 0x00;     /* current session status                            */
    resp[2] = 0x00;     /* current resource protection status (none)         */
    resp[3] = 0x00;     /* reserved                                          */
    resp[4] = 0x00;     /* session configuration id (low)                    */
    resp[5] = 0x00;     /* session configuration id (high)                   */
    *resplen = 6;
    return true;
}

/* --- SET_MTA (0xF6): latch the 32-bit Memory Transfer Address -------------- */
static bool do_set_mta(xcp_t *x, const uint8_t *req, uint8_t reqlen,
                       uint8_t *resp, uint8_t *resplen)
{
    if (!x->connected) return err(resp, resplen, XCP_ERR_SEQUENCE);
    if (reqlen < 8)    return err(resp, resplen, XCP_ERR_CMD_SYNTAX);

    x->mta_ext = req[3];            /* address extension (echoed only)        */
    x->mta     = le32(&req[4]);     /* 32-bit address, little-endian          */

    /* Point the image cursor at the requested absolute address. */
    if (bl_image_seek(x->img, x->mta) != BL_OK)
        return err(resp, resplen, XCP_ERR_OUT_OF_RANGE);
    return ok0(resp, resplen);
}

/* --- PROGRAM_START (0xD2): return the programming parameters --------------- */
static bool do_program_start(xcp_t *x, uint8_t *resp, uint8_t *resplen)
{
    if (!x->connected) return err(resp, resplen, XCP_ERR_SEQUENCE);
    x->pgm_active = true;
    resp[0] = XCP_PID_RES;
    resp[1] = 0x00;             /* reserved                                  */
    resp[2] = 0x00;             /* COMM_MODE_PGM (no block/interleaved mode)  */
    resp[3] = XCP_MAX_CTO;      /* MAX_CTO_PGM                               */
    resp[4] = 0x00;            /* MAX_BS_PGM (max block size: no block mode) */
    resp[5] = 0x00;             /* MIN_ST_PGM (min separation time)          */
    resp[6] = 0x00;             /* QUEUE_SIZE_PGM                            */
    *resplen = 7;
    return true;
}

/* --- PROGRAM_CLEAR (0xD1): erase the application region -------------------- */
static bool do_program_clear(xcp_t *x, uint8_t *resp, uint8_t *resplen)
{
    if (!x->pgm_active) return err(resp, resplen, XCP_ERR_SEQUENCE);

    /* Whole-region erase via the image manager (covers the requested range). */
    if (bl_app_erase(x->img->mm) != BL_OK)
        return err(resp, resplen, XCP_ERR_GENERIC);
    /* After erase, re-seek the cursor to the current MTA. */
    if (bl_image_seek(x->img, x->mta) != BL_OK)
        return err(resp, resplen, XCP_ERR_OUT_OF_RANGE);
    return ok0(resp, resplen);
}

/* --- PROGRAM (0xD0) / PROGRAM_NEXT (0xDA): write N elements at the MTA ------ */
static bool do_program(xcp_t *x, const uint8_t *req, uint8_t reqlen,
                       uint8_t *resp, uint8_t *resplen)
{
    if (!x->pgm_active) return err(resp, resplen, XCP_ERR_SEQUENCE);
    if (reqlen < 2)     return err(resp, resplen, XCP_ERR_CMD_SYNTAX);

    uint8_t n = req[1];                 /* number of data elements (AG=BYTE) */
    if (n == 0) return ok0(resp, resplen);   /* N=0: end-of-block, no data   */
    if ((uint32_t)n + 2u > reqlen)
        return err(resp, resplen, XCP_ERR_CMD_SYNTAX);

    /* Elements follow the PID and the count, starting at data[2]. */
    if (bl_image_write(x->img, &req[2], n) != BL_OK)
        return err(resp, resplen, XCP_ERR_OUT_OF_RANGE);
    x->mta += n;                        /* MTA auto-increments by BYTEs       */
    return ok0(resp, resplen);
}

/* --- PROGRAM_RESET (0xCF): flush and finish the programming sequence ------- */
static bool do_program_reset(xcp_t *x, uint8_t *resp, uint8_t *resplen)
{
    bl_image_end(x->img);               /* flush the last partial page        */
    x->done = true;                     /* personality will jump to the app   */
    return ok0(resp, resplen);
}

void xcp_init(xcp_t *x, bl_image_t *img)
{
    x->img        = img;
    x->mta        = 0;
    x->mta_ext    = 0;
    x->connected  = false;
    x->pgm_active = false;
    x->done       = false;
}

bool xcp_feed(xcp_t *x, const uint8_t *req, uint8_t reqlen,
              uint8_t *resp, uint8_t *resplen)
{
    if (reqlen < 1) { *resplen = 0; return false; }

    switch (req[0]) {
    case XCP_CMD_CONNECT:       return do_connect(x, resp, resplen);
    case XCP_CMD_DISCONNECT:    x->connected = false; return ok0(resp, resplen);
    case XCP_CMD_GET_STATUS:    return do_get_status(resp, resplen);
    case XCP_CMD_SYNCH:         return err(resp, resplen, XCP_ERR_CMD_SYNCH);
    case XCP_CMD_SET_MTA:       return do_set_mta(x, req, reqlen, resp, resplen);
    case XCP_CMD_PROGRAM_START: return do_program_start(x, resp, resplen);
    case XCP_CMD_PROGRAM_CLEAR: return do_program_clear(x, resp, resplen);
    case XCP_CMD_PROGRAM:
    case XCP_CMD_PROGRAM_NEXT:  return do_program(x, req, reqlen, resp, resplen);
    case XCP_CMD_PROGRAM_RESET: return do_program_reset(x, resp, resplen);
    default:                    return err(resp, resplen, XCP_ERR_CMD_UNKNOWN);
    }
}

bool xcp_complete(const xcp_t *x) { return x->done; }

/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file modbus.c
 * \brief Modbus RTU server engine: validate addr + CRC-16/Modbus, dispatch the
 *        function code, stream Write-Multiple-Registers payload to the image
 *        manager and act on the control registers. Layer B, MCU-agnostic.
 */
#include "modbus.h"

/* --- CRC-16/Modbus (poly 0xA001 reflected, init 0xFFFF) ------------------- *
 * Not provided by crc.h (which has CCITT and IEEE only), so implement it here. */
static uint16_t crc16_modbus(const uint8_t *d, uint16_t len)
{
    uint16_t crc = 0xFFFFu;
    for (uint16_t i = 0; i < len; i++) {
        crc ^= d[i];
        for (int b = 0; b < 8; b++)
            crc = (crc & 1u) ? (uint16_t)((crc >> 1) ^ 0xA001u) : (uint16_t)(crc >> 1);
    }
    return crc;
}

/* Big-endian 16-bit register field accessors (Modbus wire order). */
static uint16_t rd16(const uint8_t *p) { return (uint16_t)((p[0] << 8) | p[1]); }
static void     wr16(uint8_t *p, uint16_t v) { p[0] = (uint8_t)(v >> 8); p[1] = (uint8_t)v; }

/* Append the little-endian CRC after \p n PDU bytes; return the full ADU length. */
static uint16_t finalize(uint8_t *resp, uint16_t n)
{
    uint16_t crc = crc16_modbus(resp, n);
    resp[n]     = (uint8_t)crc;          /* CRC low byte first */
    resp[n + 1] = (uint8_t)(crc >> 8);   /* CRC high byte      */
    return (uint16_t)(n + 2);
}

/* Build an exception reply [addr][FC|0x80][code][CRC]. */
static uint16_t exception(const modbus_t *m, uint8_t fc, uint8_t code, uint8_t *resp)
{
    resp[0] = m->addr;
    resp[1] = (uint8_t)(fc | MODBUS_EXC_FLAG);
    resp[2] = code;
    return finalize(resp, 3);
}

/* --- FC 0x06 Write Single Register: control registers --------------------- */
static uint16_t write_single(modbus_t *m, const uint8_t *req, uint16_t reqlen,
                             uint8_t *resp)
{
    if (reqlen < 8)                     /* addr fc reg(2) val(2) crc(2) */
        return exception(m, MODBUS_FC_WRITE_SINGLE, MODBUS_EX_ILLEGAL_DATA_VALUE, resp);
    uint16_t reg = rd16(&req[2]);
    uint16_t val = rd16(&req[4]);

    if (reg == MODBUS_REG_CONTROL) {
        if (val == MODBUS_CMD_ERASE) {
            if (bl_app_erase(m->img->mm) != BL_OK)
                return exception(m, MODBUS_FC_WRITE_SINGLE, MODBUS_EX_DEVICE_FAILURE, resp);
            m->erased = true;
            m->status = MODBUS_STATUS_READY;
        }
    } else if (reg == MODBUS_REG_GO) {
        if (val == MODBUS_GO_RUN) {
            bl_image_end(m->img);          /* flush the last partial page */
            m->go = true;
            m->done = true;
            m->status = MODBUS_STATUS_DONE;
        }
    } else {
        return exception(m, MODBUS_FC_WRITE_SINGLE, MODBUS_EX_ILLEGAL_DATA_ADDR, resp);
    }

    /* Echo the request (addr fc reg val) with a fresh CRC. */
    resp[0] = m->addr;
    resp[1] = MODBUS_FC_WRITE_SINGLE;
    wr16(&resp[2], reg);
    wr16(&resp[4], val);
    return finalize(resp, 6);
}

/* --- FC 0x10 Write Multiple Registers: firmware payload channel ----------- */
static uint16_t write_multiple(modbus_t *m, const uint8_t *req, uint16_t reqlen,
                               uint8_t *resp)
{
    if (reqlen < 9)                    /* addr fc start(2) qty(2) bc crc(2) */
        return exception(m, MODBUS_FC_WRITE_MULTIPLE, MODBUS_EX_ILLEGAL_DATA_VALUE, resp);
    uint16_t start = rd16(&req[2]);
    uint16_t qty   = rd16(&req[4]);
    uint8_t  bc    = req[6];
    if (qty == 0 || bc != (uint8_t)(qty * 2u) ||
        reqlen != (uint16_t)(7u + bc + 2u))
        return exception(m, MODBUS_FC_WRITE_MULTIPLE, MODBUS_EX_ILLEGAL_DATA_VALUE, resp);

    /* Stream the register bytes (big-endian on the wire) straight to flash. */
    if (bl_image_write(m->img, &req[7], bc) != BL_OK)
        return exception(m, MODBUS_FC_WRITE_MULTIPLE, MODBUS_EX_DEVICE_FAILURE, resp);

    /* Standard reply: addr fc start qty. */
    resp[0] = m->addr;
    resp[1] = MODBUS_FC_WRITE_MULTIPLE;
    wr16(&resp[2], start);
    wr16(&resp[4], qty);
    return finalize(resp, 6);
}

/* --- FC 0x03 Read Holding Registers: status/version ----------------------- */
static uint16_t read_holding(modbus_t *m, const uint8_t *req, uint16_t reqlen,
                             uint8_t *resp)
{
    if (reqlen < 8)                    /* addr fc start(2) qty(2) crc(2) */
        return exception(m, MODBUS_FC_READ_HOLDING, MODBUS_EX_ILLEGAL_DATA_VALUE, resp);
    uint16_t start = rd16(&req[2]);
    uint16_t qty   = rd16(&req[4]);
    if (qty == 0 || qty > 8)
        return exception(m, MODBUS_FC_READ_HOLDING, MODBUS_EX_ILLEGAL_DATA_VALUE, resp);

    resp[0] = m->addr;
    resp[1] = MODBUS_FC_READ_HOLDING;
    resp[2] = (uint8_t)(qty * 2u);
    for (uint16_t i = 0; i < qty; i++) {
        uint16_t reg = (uint16_t)(start + i);
        uint16_t v;
        if (reg == MODBUS_REG_STATUS)       v = m->status;
        else if (reg == MODBUS_REG_VERSION) v = MODBUS_VERSION;
        else return exception(m, MODBUS_FC_READ_HOLDING, MODBUS_EX_ILLEGAL_DATA_ADDR, resp);
        wr16(&resp[3 + i * 2], v);
    }
    return finalize(resp, (uint16_t)(3u + qty * 2u));
}

void modbus_init(modbus_t *m, bl_image_t *img, uint8_t addr)
{
    m->img    = img;
    m->addr   = addr ? addr : (uint8_t)MODBUS_SLAVE_ADDR;
    m->status = MODBUS_STATUS_IDLE;
    m->erased = false;
    m->go     = false;
    m->done   = false;
}

bool modbus_feed(modbus_t *m, const uint8_t *req, uint16_t reqlen,
                 uint8_t *resp, uint16_t *resplen)
{
    *resplen = 0;
    if (reqlen < 4) return false;                    /* addr+fc+crc(2) minimum */

    /* Validate the trailing CRC; a corrupt frame is silently dropped. */
    uint16_t rx_crc = (uint16_t)(req[reqlen - 2] | (req[reqlen - 1] << 8));
    if (crc16_modbus(req, (uint16_t)(reqlen - 2)) != rx_crc) return false;

    uint8_t addr = req[0];
    if (addr != m->addr && addr != MODBUS_BROADCAST) return false;  /* not for us */
    bool bcast = (addr == MODBUS_BROADCAST);
    uint8_t fc = req[1];

    uint16_t n;
    switch (fc) {
    case MODBUS_FC_WRITE_SINGLE:   n = write_single(m, req, reqlen, resp);   break;
    case MODBUS_FC_WRITE_MULTIPLE: n = write_multiple(m, req, reqlen, resp); break;
    case MODBUS_FC_READ_HOLDING:   n = read_holding(m, req, reqlen, resp);   break;
    default:
        n = exception(m, fc, MODBUS_EX_ILLEGAL_FUNCTION, resp);
        break;
    }

    if (bcast) return false;          /* broadcast: action taken, no reply */
    *resplen = n;
    return n > 0;
}

bool modbus_complete(const modbus_t *m) { return m->done; }

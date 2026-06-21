/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file stk500.c
 * \brief STK500v2 (AVR068) message engine used by `avrdude -c stk500v2` and the
 *        Arduino AVR serial upload. Byte-fed framing:
 *          MESSAGE_START(0x1B) SEQ SIZE_H SIZE_L TOKEN(0x0E) BODY... CHECKSUM(XOR)
 *        A complete, checksum-valid message is dispatched and answered in the same
 *        framing. Flash work is delegated to the image manager (bl_protocol.h);
 *        this module stays transport- and MCU-agnostic (testable on the host).
 */
#include "stk500.h"
#include "crc.h"

#define MSG_START   0x1Bu
#define TOKEN       0x0Eu

/* Selected commands beyond those in stk500.h. */
#define STK_CMD_SET_PARAMETER      0x02
#define STK_CMD_CHIP_ERASE_ISP     0x12

enum { ST_START, ST_SEQ, ST_SZ1, ST_SZ2, ST_TOKEN, ST_BODY, ST_CKSUM };

void stk500_init(stk500_t *s, stk500_variant_t variant, stk500_emit_fn emit, bl_image_t *img)
{
    s->variant = variant; s->emit = emit; s->img = img;
    s->address = 0; s->seq = 0; s->state = ST_START;
    s->msg_len = 0; s->msg_pos = 0; s->checksum = 0;
}

/* Emit a framed response carrying \p body[0..len). */
static void send_response(stk500_t *s, const uint8_t *body, uint16_t len)
{
    uint8_t ck = 0;
    uint8_t hdr[5] = { MSG_START, s->seq, (uint8_t)(len >> 8), (uint8_t)(len & 0xFF), TOKEN };
    for (uint8_t i = 0; i < 5; i++) { ck ^= hdr[i]; s->emit(hdr[i]); }
    for (uint16_t i = 0; i < len; i++) { ck ^= body[i]; s->emit(body[i]); }
    s->emit(ck);
}

static void answer_status(stk500_t *s, uint8_t cmd, uint8_t status)
{
    uint8_t b[2] = { cmd, status };
    send_response(s, b, 2);
}

/* Dispatch a complete, checksum-valid message in s->body[0..msg_len). */
static void dispatch(stk500_t *s)
{
    uint8_t *b = s->body;
    uint8_t cmd = b[0];

    switch (cmd) {
    case STK_CMD_SIGN_ON: {
        static const char sig[] = "AVRISP_2";
        uint8_t r[11]; r[0] = cmd; r[1] = STK_STATUS_CMD_OK; r[2] = 8;
        for (uint8_t i = 0; i < 8; i++) r[3 + i] = (uint8_t)sig[i];
        send_response(s, r, 11);
        break;
    }
    case STK_CMD_SET_PARAMETER:
        answer_status(s, cmd, STK_STATUS_CMD_OK);
        break;
    case STK_CMD_GET_PARAMETER: {
        uint8_t p = b[1], v;
        switch (p) {
        case 0x90: v = 0x02; break;   /* HW_VER    */
        case 0x91: v = 0x02; break;   /* SW_MAJOR  */
        case 0x92: v = 0x0A; break;   /* SW_MINOR  */
        case 0x84: v = 0x32; break;   /* VTARGET   */
        default:   v = 0x00; break;
        }
        uint8_t r[3] = { cmd, STK_STATUS_CMD_OK, v };
        send_response(s, r, 3);
        break;
    }
    case STK_CMD_LOAD_ADDRESS: {
        /* 32-bit big-endian WORD address (bit31 = flash). AVR: byte = word*2. */
        uint32_t word = ((uint32_t)b[1] << 24) | ((uint32_t)b[2] << 16)
                      | ((uint32_t)b[3] << 8)  | (uint32_t)b[4];
        s->address = (bl_addr_t)((word & 0x7FFFFFFFu) << 1);
        bl_image_seek(s->img, s->address);
        answer_status(s, cmd, STK_STATUS_CMD_OK);
        break;
    }
    case STK_CMD_ENTER_PROGMODE_ISP:
        answer_status(s, cmd, STK_STATUS_CMD_OK);
        break;
    case STK_CMD_CHIP_ERASE_ISP:
        bl_app_erase(s->img->mm);
        answer_status(s, cmd, STK_STATUS_CMD_OK);
        break;
    case STK_CMD_PROGRAM_FLASH_ISP: {
        /* body: cmd, nBytes_H, nBytes_L, mode, delay, c1,c2,c3, p1,p2, data... */
        uint16_t n = (uint16_t)((b[1] << 8) | b[2]);
        bl_status_t st = bl_image_write(s->img, &b[10], n);
        answer_status(s, cmd, st == BL_OK ? STK_STATUS_CMD_OK : STK_STATUS_CMD_FAILED);
        break;
    }
    case STK_CMD_READ_FLASH_ISP: {
        /* body: cmd, nBytes_H, nBytes_L, cmd1. Answer: cmd, OK, data..., OK. */
        uint16_t n = (uint16_t)((b[1] << 8) | b[2]);
        if (n > 256) n = 256;
        uint8_t r[260];
        r[0] = cmd; r[1] = STK_STATUS_CMD_OK;
        hal_flash_read(s->address, &r[2], n);
        r[2 + n] = STK_STATUS_CMD_OK;
        s->address += n;
        send_response(s, r, (uint16_t)(n + 3));
        break;
    }
    case STK_CMD_LEAVE_PROGMODE_ISP:
        bl_image_end(s->img);
        answer_status(s, cmd, STK_STATUS_CMD_OK);
        break;
    case STK_CMD_SPI_MULTI: {
        /* avrdude reads the device signature here; answer neutral OK + zero bytes. */
        uint8_t numRx = b[2];
        uint8_t r[40]; r[0] = cmd; r[1] = STK_STATUS_CMD_OK;
        for (uint8_t i = 0; i < numRx && i < 36; i++) r[2 + i] = 0;
        r[2 + numRx] = STK_STATUS_CMD_OK;
        send_response(s, r, (uint16_t)(numRx + 3));
        break;
    }
    default:
        answer_status(s, cmd, STK_STATUS_CMD_FAILED);
        break;
    }
}

bl_status_t stk500_feed(stk500_t *s, uint8_t byte)
{
    switch (s->state) {
    case ST_START:
        if (byte == MSG_START) { s->checksum = byte; s->state = ST_SEQ; }
        break;
    case ST_SEQ:
        s->seq = byte; s->checksum ^= byte; s->state = ST_SZ1; break;
    case ST_SZ1:
        s->msg_len = (uint16_t)(byte << 8); s->checksum ^= byte; s->state = ST_SZ2; break;
    case ST_SZ2:
        s->msg_len |= byte; s->checksum ^= byte; s->state = ST_TOKEN; break;
    case ST_TOKEN:
        if (byte == TOKEN && s->msg_len <= sizeof(s->body)) {
            s->checksum ^= byte; s->msg_pos = 0; s->state = ST_BODY;
        } else { s->state = ST_START; }
        break;
    case ST_BODY:
        s->body[s->msg_pos++] = byte; s->checksum ^= byte;
        if (s->msg_pos >= s->msg_len) s->state = ST_CKSUM;
        break;
    case ST_CKSUM:
        if (byte == s->checksum) dispatch(s);
        s->state = ST_START;
        break;
    default:
        s->state = ST_START; break;
    }
    return BL_OK;
}

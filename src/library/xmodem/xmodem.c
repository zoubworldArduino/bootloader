/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file xmodem.c
 * \brief XMODEM receiver engine: byte-fed FSM decoding SOH(128)/STX(1024) frames
 *        [seq][~seq][data][CRC16|checksum] and streaming the payload to the image
 *        manager. Sends 'C' to request CRC-16/CCITT mode (checksum is the fallback
 *        when the transfer runs without the 'C' handshake). Layer B, MCU-agnostic.
 *
 * Block buffering note: the whole data field is staged into \ref xmodem_t::blk,
 * so the trailer (CRC/checksum) is validated against a one-shot recompute over the
 * staged block; only then is the block handed to \ref bl_image_write. ACK on a good
 * block, NAK on a bad CRC/sequence, ACK on EOT.
 */
#include "xmodem.h"
#include "crc.h"

/* Receive FSM, packed into xmodem_t::state.
 *   bits [2:0] phase   bit3 F_CRC (CRC mode)   bit4 F_STX (1024-byte block)
 *   bits [15:8] last received sequence number. */
#define PH_IDLE   0u    /**< waiting for SOH/STX/EOT/CAN        */
#define PH_SEQ    1u    /**< waiting for the sequence byte      */
#define PH_NSEQ   2u    /**< waiting for the complemented seq   */
#define PH_DATA   3u    /**< receiving the data field           */
#define PH_CK     4u    /**< receiving CRC16 / checksum trailer */
#define PH_MASK   0x07u
#define F_CRC     0x08u
#define F_STX     0x10u

static unsigned ph(const xmodem_t *x) { return x->state & PH_MASK; }
static void set_ph(xmodem_t *x, unsigned p) { x->state = (uint16_t)((x->state & ~PH_MASK) | p); }
static uint16_t data_len(const xmodem_t *x) { return (x->state & F_STX) ? 1024u : 128u; }
static uint8_t  rx_seq(const xmodem_t *x) { return (uint8_t)(x->state >> 8); }
static void set_seq(xmodem_t *x, uint8_t s) { x->state = (uint16_t)((x->state & 0x00FFu) | ((uint16_t)s << 8)); }

/* Back to idle, keeping the CRC-mode choice and block counter. */
static void reset_frame(xmodem_t *x) { x->state &= (uint16_t)(F_CRC); x->idx = 0; }

/* Validate sequence, program the block and acknowledge (or NAK). */
static void commit_block(xmodem_t *x)
{
    uint8_t seq = rx_seq(x);
    if (seq == x->block_no) {                 /* the next expected block */
        if (bl_image_write(x->img, x->blk, data_len(x)) != BL_OK) {
            x->emit(XM_NAK);                  /* flash/range error → ask retransmit */
            return;
        }
        x->block_no++;
        x->emit(XM_ACK);
    } else if (seq == (uint8_t)(x->block_no - 1)) {
        x->emit(XM_ACK);                      /* duplicate (our ACK was lost) */
    } else {
        x->emit(XM_NAK);                      /* out of sequence */
    }
}

void xmodem_init(xmodem_t *x, xmodem_variant_t variant,
                 xmodem_emit_fn emit, bl_image_t *img)
{
    x->variant  = variant;
    x->emit     = emit;
    x->img      = img;
    x->block_no = 1;                          /* XMODEM blocks are 1-based */
    x->state    = PH_IDLE;
    x->idx      = 0;
}

bl_status_t xmodem_start(xmodem_t *x)
{
    x->state = PH_IDLE | F_CRC;               /* request CRC-16 mode */
    x->idx   = 0;
    return x->emit(XM_C);
}

bl_status_t xmodem_feed(xmodem_t *x, uint8_t byte)
{
    switch (ph(x)) {
    case PH_IDLE:
        if (byte == XM_SOH) { set_ph(x, PH_SEQ); x->state &= (uint16_t)~F_STX; }
        else if (byte == XM_STX) { set_ph(x, PH_SEQ); x->state |= F_STX; }
        else if (byte == XM_EOT) { x->emit(XM_ACK); bl_image_end(x->img); return BL_OK; }
        else if (byte == XM_CAN) { reset_frame(x); }   /* host aborted */
        /* anything else (line idle/garbage) is ignored */
        break;

    case PH_SEQ:
        set_seq(x, byte);
        set_ph(x, PH_NSEQ);
        break;

    case PH_NSEQ:
        if (byte != (uint8_t)~rx_seq(x)) {    /* header corrupt */
            x->emit(XM_NAK);
            reset_frame(x);
        } else {
            set_ph(x, PH_DATA);
            x->idx = 0;
        }
        break;

    case PH_DATA:
        x->blk[x->idx++] = byte;
        if (x->idx >= data_len(x)) { set_ph(x, PH_CK); x->idx = 0; }
        break;

    case PH_CK:
        if (x->state & F_CRC) {
            if ((x->idx & 0xFFu) == 0) {       /* first (high) CRC byte */
                x->idx = (uint16_t)(((uint16_t)byte << 8) | 1u);
                break;                         /* wait for the low byte */
            }
            uint16_t rcv = (uint16_t)((x->idx & 0xFF00u) | byte);
            if (rcv == crc16_ccitt(x->blk, data_len(x))) commit_block(x);
            else x->emit(XM_NAK);
        } else {                               /* 8-bit additive checksum */
            uint8_t sum = 0;
            uint16_t n = data_len(x);
            for (uint16_t i = 0; i < n; i++) sum = (uint8_t)(sum + x->blk[i]);
            if (byte == sum) commit_block(x);
            else x->emit(XM_NAK);
        }
        reset_frame(x);
        break;

    default:
        reset_frame(x);
        break;
    }
    return BL_ERR_BUSY;                        /* still mid-transfer */
}

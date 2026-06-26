/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file isotp.c
 * \brief ISO-TP (ISO 15765-2) reassembly/segmentation engine on classic CAN.
 *        Layer B, MCU-agnostic: pure frame in / frame out, no bus, no flash.
 */
#include "isotp.h"

/* Internal TX FSM states (stored in isotp_t::tx_state). */
enum { TXS_IDLE = 0, TXS_SF, TXS_FF, TXS_WAIT_FC, TXS_CF, TXS_DONE };

static void frame_zero(isotp_frame_t *f, uint16_t id)
{
    f->id = id;
    f->len = 8;
    for (int i = 0; i < 8; i++) f->data[i] = 0;
}

void isotp_init(isotp_t *t, uint16_t rx_id, uint16_t tx_id,
                uint8_t *rx_buf, uint16_t rx_cap)
{
    t->rx_id = rx_id;
    t->tx_id = tx_id;
    t->rx_buf = rx_buf;
    t->rx_cap = rx_cap;
    t->rx_len = 0;
    t->rx_idx = 0;
    t->rx_sn = 0;
    t->rx_active = false;
    t->tx_data = NULL;
    t->tx_len = 0;
    t->tx_idx = 0;
    t->tx_sn = 0;
    t->tx_state = TXS_IDLE;
}

const uint8_t *isotp_rx_data(const isotp_t *t) { return t->rx_buf; }
uint16_t       isotp_rx_size(const isotp_t *t) { return t->rx_len; }

/* Build a Flow Control frame (FS in low nibble; BS=0, STmin=0). */
static void build_fc(const isotp_t *t, isotp_frame_t *out, uint8_t fs)
{
    frame_zero(out, t->tx_id);
    out->data[0] = (uint8_t)((ISOTP_PCI_FC << 4) | (fs & 0x0F));
}

isotp_rx_t isotp_rx_frame(isotp_t *t, const isotp_frame_t *in, isotp_frame_t *out)
{
    if (in->id != t->rx_id || in->len < 1) return ISOTP_RX_IGNORE;

    uint8_t pci = (uint8_t)(in->data[0] >> 4);
    switch (pci) {
    case ISOTP_PCI_SF: {
        uint8_t n = (uint8_t)(in->data[0] & 0x0F);
        if (n == 0 || n > 7 || n > (in->len - 1) || n > t->rx_cap)
            return ISOTP_RX_IGNORE;
        for (uint8_t i = 0; i < n; i++) t->rx_buf[i] = in->data[1 + i];
        t->rx_len = n;
        t->rx_idx = n;
        t->rx_active = false;
        return ISOTP_RX_DONE;
    }
    case ISOTP_PCI_FF: {
        if (in->len < 2) return ISOTP_RX_IGNORE;
        uint16_t total = (uint16_t)(((in->data[0] & 0x0F) << 8) | in->data[1]);
        if (total <= 7) return ISOTP_RX_IGNORE;       /* not a valid FF */
        if (total > t->rx_cap) {                       /* cannot buffer it */
            t->rx_active = false;
            build_fc(t, out, ISOTP_FS_OVFLW);
            return ISOTP_RX_FC;
        }
        for (uint8_t i = 0; i < 6; i++) t->rx_buf[i] = in->data[2 + i];
        t->rx_len = total;
        t->rx_idx = 6;
        t->rx_sn = 1;
        t->rx_active = true;
        build_fc(t, out, ISOTP_FS_CTS);
        return ISOTP_RX_FC;
    }
    case ISOTP_PCI_CF: {
        if (!t->rx_active) return ISOTP_RX_IGNORE;
        uint8_t sn = (uint8_t)(in->data[0] & 0x0F);
        if (sn != t->rx_sn) {                          /* lost frame → abort */
            t->rx_active = false;
            return ISOTP_RX_IGNORE;
        }
        uint16_t remain = (uint16_t)(t->rx_len - t->rx_idx);
        uint16_t take = remain < 7 ? remain : 7;
        if (take > (uint16_t)(in->len - 1)) take = (uint16_t)(in->len - 1);
        for (uint16_t i = 0; i < take; i++) t->rx_buf[t->rx_idx + i] = in->data[1 + i];
        t->rx_idx = (uint16_t)(t->rx_idx + take);
        t->rx_sn = (uint8_t)((t->rx_sn + 1) & 0x0F);   /* 15 → 0 rollover */
        if (t->rx_idx >= t->rx_len) {
            t->rx_active = false;
            return ISOTP_RX_DONE;
        }
        return ISOTP_RX_NONE;
    }
    default:                                            /* FC or unknown */
        return ISOTP_RX_IGNORE;
    }
}

void isotp_tx_begin(isotp_t *t, const uint8_t *data, uint16_t len)
{
    t->tx_data = data;
    t->tx_len = len;
    t->tx_idx = 0;
    t->tx_sn = 1;
    t->tx_state = (len <= 7) ? TXS_SF : TXS_FF;
}

isotp_tx_t isotp_tx_next(isotp_t *t, isotp_frame_t *out)
{
    switch (t->tx_state) {
    case TXS_SF:
        frame_zero(out, t->tx_id);
        out->data[0] = (uint8_t)((ISOTP_PCI_SF << 4) | (t->tx_len & 0x0F));
        for (uint16_t i = 0; i < t->tx_len; i++) out->data[1 + i] = t->tx_data[i];
        t->tx_state = TXS_DONE;
        return ISOTP_TX_FRAME;

    case TXS_FF:
        frame_zero(out, t->tx_id);
        out->data[0] = (uint8_t)((ISOTP_PCI_FF << 4) | ((t->tx_len >> 8) & 0x0F));
        out->data[1] = (uint8_t)t->tx_len;
        for (uint16_t i = 0; i < 6; i++) out->data[2 + i] = t->tx_data[i];
        t->tx_idx = 6;
        t->tx_state = TXS_WAIT_FC;
        return ISOTP_TX_FRAME;

    case TXS_WAIT_FC:
        return ISOTP_TX_WAIT_FC;

    case TXS_CF: {
        frame_zero(out, t->tx_id);
        out->data[0] = (uint8_t)((ISOTP_PCI_CF << 4) | (t->tx_sn & 0x0F));
        uint16_t remain = (uint16_t)(t->tx_len - t->tx_idx);
        uint16_t take = remain < 7 ? remain : 7;
        for (uint16_t i = 0; i < take; i++) out->data[1 + i] = t->tx_data[t->tx_idx + i];
        t->tx_idx = (uint16_t)(t->tx_idx + take);
        t->tx_sn = (uint8_t)((t->tx_sn + 1) & 0x0F);
        if (t->tx_idx >= t->tx_len) t->tx_state = TXS_DONE;
        return ISOTP_TX_FRAME;
    }
    case TXS_DONE:
    default:
        return ISOTP_TX_DONE;
    }
}

bl_status_t isotp_tx_fc(isotp_t *t, const isotp_frame_t *fc)
{
    if (t->tx_state != TXS_WAIT_FC) return BL_ERR;
    if (fc->len < 1 || (fc->data[0] >> 4) != ISOTP_PCI_FC) return BL_ERR_PARAM;
    uint8_t fs = (uint8_t)(fc->data[0] & 0x0F);
    if (fs == ISOTP_FS_WAIT)  return BL_ERR_BUSY;       /* caller may re-await   */
    if (fs != ISOTP_FS_CTS)   return BL_ERR;            /* overflow/abort        */
    t->tx_state = TXS_CF;                               /* CTS → burst all CFs   */
    return BL_OK;
}

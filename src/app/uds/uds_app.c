/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file uds_app.c
 * \brief UDS personality: ISO 14229 flash programming over CAN, segmented with
 *        ISO-TP (ISO 15765-2). Erases the app region, opens an image session,
 *        then reassembles request PDUs from CAN frames, runs the UDS server, and
 *        segments each response PDU back onto the bus until an ECUReset triggers
 *        the jump. bl_main() (src/core) owns the trigger/jump flow and calls
 *        begin()/run(). Mirrors canopen_app.c.
 *
 * The M_CAN transport (driver_mcan_samc21) bridges byte-stream <-> CAN frames: a
 * bootloader CAN frame is exactly 8 data bytes, so we assemble one frame per 8
 * bytes drained from the transport and flush each 8-byte frame back out. The
 * driver accepts all ids; only the boot host talks to us, so the frame id is set
 * to our ISO-TP request id on RX and to the response id on TX.
 */
#include "bl_app.h"
#include "hal.h"
#include "transport.h"
#include "bl_protocol.h"
#include "app_transport.h"
#include "isotp.h"
#include "uds.h"

#ifndef UDS_ISOTP_BUF
#define UDS_ISOTP_BUF   512u           /* reassembly buffer; >= maxBlockLength */
#endif

static uint8_t    s_page[64];
static uint8_t    s_rxbuf[UDS_ISOTP_BUF];
static bl_image_t s_img;
static isotp_t    s_tp;
static uds_t      s_uds;

/* Read exactly one 8-byte CAN frame worth of data from the transport. */
static void read_frame(isotp_frame_t *f)
{
    f->id  = (uint16_t)ISOTP_RX_ID;
    f->len = 8;
    for (int i = 0; i < 8; i++) {
        int c;
        do { c = transport_getc(); } while (c < 0);
        f->data[i] = (uint8_t)c;
    }
}

/* Emit one CAN frame's 8 data bytes and push them out as a frame. */
static void write_frame(const isotp_frame_t *f)
{
    for (int i = 0; i < 8; i++) transport_putc(f->data[i]);
    const transport_drv_t *drv = transport_active();
    if (drv && drv->flush) drv->flush();
}

/* Segment a response PDU over ISO-TP and stream the frames out. */
static void send_pdu(const uint8_t *pdu, uint16_t len)
{
    isotp_tx_begin(&s_tp, pdu, len);
    for (;;) {
        isotp_frame_t f;
        isotp_tx_t st = isotp_tx_next(&s_tp, &f);
        if (st == ISOTP_TX_FRAME) {
            write_frame(&f);
        } else if (st == ISOTP_TX_WAIT_FC) {
            isotp_frame_t fc;
            read_frame(&fc);                 /* expect the tester's Flow Control */
            if (isotp_tx_fc(&s_tp, &fc) != BL_OK) return;   /* abort on non-CTS  */
        } else {
            return;                          /* ISOTP_TX_DONE */
        }
    }
}

static void uds_app_begin(void)
{
    bl_setup_transport();                    /* CAN, per config (TRANSPORT=can) */
    bl_app_erase(hal_memmap());
    bl_image_begin(&s_img, s_page);
    isotp_init(&s_tp, ISOTP_RX_ID, ISOTP_TX_ID, s_rxbuf, sizeof s_rxbuf);
    uds_init(&s_uds, &s_img);
    hal_led(true);
}

static void uds_app_run(void)
{
    for (;;) {
        isotp_frame_t in, fc;
        read_frame(&in);
        isotp_rx_t r = isotp_rx_frame(&s_tp, &in, &fc);
        if (r == ISOTP_RX_FC) {
            write_frame(&fc);                /* acknowledge a First Frame        */
        } else if (r == ISOTP_RX_DONE) {
            const uint8_t *resp;
            uint16_t n = uds_process(&s_uds, isotp_rx_data(&s_tp),
                                     isotp_rx_size(&s_tp), &resp);
            send_pdu(resp, n);
            if (uds_complete(&s_uds))
                hal_jump_to_app(hal_memmap()->app_base);   /* no return on HW */
        }
    }
}

static const bl_app_t k_app_uds = {
    .name = "uds", .begin = uds_app_begin, .run = uds_app_run,
};

const bl_app_t *bl_app_selected(void) { return &k_app_uds; }

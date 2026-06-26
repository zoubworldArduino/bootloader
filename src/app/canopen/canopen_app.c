/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file canopen_app.c
 * \brief CANopen personality: CiA 302 SDO firmware download over CAN. Erases the
 *        app region, opens an image session, then serves SDO download requests
 *        (0x600+id) and emits responses (0x580+id) until the host writes Program
 *        Control = start (or the domain download completes) → jump to the app.
 *        bl_main() (src/core) owns the trigger/jump flow and calls begin()/run().
 *
 * The M_CAN transport (driver_mcan_samc21) bridges byte-stream <-> CAN frames: a
 * bootloader SDO frame is exactly 8 data bytes, so we assemble one request frame
 * per 8 bytes drained from the transport and flush each 8-byte response back as a
 * single CAN frame. The request COB-id is taken as the node's SDO-rx id (the
 * driver accepts all ids; only the boot host talks to us on the bus).
 */
#include "bl_app.h"
#include "hal.h"
#include "transport.h"
#include "bl_protocol.h"
#include "app_transport.h"
#include "canopen.h"

static uint8_t    s_page[64];
static bl_image_t s_img;
static canopen_t  s_eng;

/* Read exactly one 8-byte CAN frame worth of data from the transport. */
static bool read_frame(canopen_frame_t *f)
{
    f->id  = (uint16_t)CANOPEN_SDO_RX(s_eng.node_id);
    f->len = 8;
    for (int i = 0; i < 8; i++) {
        int c;
        do { c = transport_getc(); } while (c < 0);
        f->data[i] = (uint8_t)c;
    }
    return true;
}

/* Emit one response frame's 8 data bytes and push them out as a CAN frame. */
static void write_frame(const canopen_frame_t *f)
{
    for (int i = 0; i < 8; i++) transport_putc(f->data[i]);
    const transport_drv_t *drv = transport_active();
    if (drv && drv->flush) drv->flush();
}

static void canopen_app_begin(void)
{
    bl_setup_transport();                 /* CAN, per config (TRANSPORT=can) */
    bl_app_erase(hal_memmap());
    bl_image_begin(&s_img, s_page);
    canopen_init(&s_eng, &s_img, CANOPEN_NODE_ID);
    hal_led(true);
}

static void canopen_app_run(void)
{
    for (;;) {
        canopen_frame_t req, resp;
        read_frame(&req);
        if (canopen_feed(&s_eng, &req, &resp))
            write_frame(&resp);
        if (canopen_complete(&s_eng))
            hal_jump_to_app(hal_memmap()->app_base);   /* no return on hardware */
    }
}

static const bl_app_t k_app_canopen = {
    .name = "canopen", .begin = canopen_app_begin, .run = canopen_app_run,
};

const bl_app_t *bl_app_selected(void) { return &k_app_canopen; }

/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file xcp_app.c
 * \brief XCP personality: ASAM XCP flash-programming sequence over USART. Erases
 *        the app region, opens an image session, then serves XCP command packets
 *        and emits responses until the host sends PROGRAM_RESET -> jump to the app.
 *        bl_main() (src/core) owns the trigger/jump flow and calls begin()/run().
 *
 * Byte-stream framing (XCP-on-RS232 style): each packet is preceded by a single
 * LEN byte giving the number of packet bytes that follow. We read one request
 * packet (LEN + LEN bytes), feed it to the engine, and write the response back
 * the same way (LEN + LEN bytes). The XCP command PID is the first packet byte.
 */
#include "bl_app.h"
#include "hal.h"
#include "transport.h"
#include "bl_protocol.h"
#include "app_transport.h"
#include "xcp.h"

static uint8_t    s_page[64];
static bl_image_t s_img;
static xcp_t      s_eng;

/* Block until one byte is available on the active transport. */
static uint8_t read_byte(void)
{
    int c;
    do { c = transport_getc(); } while (c < 0);
    return (uint8_t)c;
}

/* Read one length-prefixed request packet into \p buf; returns the length. */
static uint8_t read_packet(uint8_t *buf)
{
    uint8_t len = read_byte();
    if (len > XCP_MAX_CTO) len = XCP_MAX_CTO;
    for (uint8_t i = 0; i < len; i++) buf[i] = read_byte();
    return len;
}

/* Write one length-prefixed response packet and drain the transport. */
static void write_packet(const uint8_t *buf, uint8_t len)
{
    transport_putc(len);
    for (uint8_t i = 0; i < len; i++) transport_putc(buf[i]);
    const transport_drv_t *drv = transport_active();
    if (drv && drv->flush) drv->flush();
}

static void xcp_app_begin(void)
{
    bl_setup_transport();                 /* USART or I2C, per config */
    bl_app_erase(hal_memmap());
    bl_image_begin(&s_img, s_page);
    xcp_init(&s_eng, &s_img);
    hal_led(true);
}

static void xcp_app_run(void)
{
    for (;;) {
        uint8_t req[XCP_MAX_CTO], resp[XCP_MAX_CTO], resplen = 0;
        uint8_t reqlen = read_packet(req);
        if (xcp_feed(&s_eng, req, reqlen, resp, &resplen))
            write_packet(resp, resplen);
        if (xcp_complete(&s_eng))
            hal_jump_to_app(hal_memmap()->app_base);   /* no return on hardware */
    }
}

static const bl_app_t k_app_xcp = {
    .name = "xcp", .begin = xcp_app_begin, .run = xcp_app_run,
};

const bl_app_t *bl_app_selected(void) { return &k_app_xcp; }

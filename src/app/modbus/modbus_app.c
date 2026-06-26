/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file modbus_app.c
 * \brief modbus personality: Modbus RTU slave/server over USART (RS-485). Wires the
 *        config-selected byte transport to the Modbus engine. The host master flashes
 *        the image with Write Multiple Registers and drives the CONTROL/GO registers
 *        to erase and jump. bl_main() (src/core) owns the trigger/jump flow and calls
 *        begin()/run().
 *
 * RTU framing is delimited by ~3.5 character times of bus silence. The byte transport
 * exposes no timing, so we accumulate received bytes and treat a run of empty getc()
 * polls (FRAME_GAP) as the end-of-frame silence: when it elapses, the buffered ADU is
 * fed to the engine and any response is emitted. Erase is on demand (CONTROL register),
 * so begin() only opens the image session — it does not pre-erase.
 */
#include "bl_app.h"
#include "hal.h"
#include "transport.h"
#include "bl_protocol.h"
#include "app_transport.h"
#include "modbus.h"

/** Empty-poll count that stands in for the 3.5-char inter-frame silence. */
#ifndef MODBUS_FRAME_GAP
#define MODBUS_FRAME_GAP  2000u
#endif

static uint8_t    s_page[64];
static bl_image_t s_img;
static modbus_t   s_eng;
static uint8_t    s_rx[MODBUS_RTU_MAX];
static uint8_t    s_tx[MODBUS_RTU_MAX];

static void modbus_app_begin(void)
{
    bl_setup_transport();                 /* USART / RS-485, per config */
    bl_image_begin(&s_img, s_page);
    modbus_init(&s_eng, &s_img, MODBUS_SLAVE_ADDR);
    hal_led(true);
}

/* Process a complete buffered frame: feed the engine, emit the reply, maybe jump. */
static void serve(uint16_t len)
{
    uint16_t rlen = 0;
    if (modbus_feed(&s_eng, s_rx, len, s_tx, &rlen) && rlen) {
        for (uint16_t i = 0; i < rlen; i++) transport_putc(s_tx[i]);
        const transport_drv_t *drv = transport_active();
        if (drv && drv->flush) drv->flush();
    }
    if (modbus_complete(&s_eng))
        hal_jump_to_app(hal_memmap()->app_base);   /* no return on hardware */
}

static void modbus_app_run(void)
{
    uint16_t len = 0;
    uint32_t idle = 0;
    for (;;) {
        int c = transport_getc();
        if (c >= 0) {
            if (len < sizeof(s_rx)) s_rx[len++] = (uint8_t)c;
            idle = 0;
        } else if (len > 0 && ++idle >= MODBUS_FRAME_GAP) {
            serve(len);                   /* inter-frame silence → frame complete */
            len = 0;
            idle = 0;
        }
    }
}

static const bl_app_t k_app_modbus = {
    .name = "modbus", .begin = modbus_app_begin, .run = modbus_app_run,
};

const bl_app_t *bl_app_selected(void) { return &k_app_modbus; }
